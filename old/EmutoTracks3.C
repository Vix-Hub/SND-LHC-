#include "ShipMCTrack.h"
#include "EmulsionDetPoint.h"
#include "TGeoManager.h"

#include <map>

#define USE_LOCAL_BRICK_COORDINATES 0


void EmutoTracks3(){

    cout << " --- importing geometry --- " << endl;
    if (!gGeoManager)
        new TGeoManager("sndgeo", "SND@LHC geometry");

    gGeoManager->Import(
        "/eos/experiment/sndlhc/users/dancc/NUSIM/numu_inBrick21/1/geofile_full.Genie-TGeant4.root"
    );

    cout << " --- opening file --- " << endl;
    TFile* input_file = TFile::Open(
        "/eos/experiment/sndlhc/users/dancc/NUSIM/numu_inBrick21/1/sndLHC.Genie-TGeant4.root",
        "READ"
    );

    EmulsionDet emureader;

    // input trees
    TTreeReader reader("cbmsim", input_file);
    TTreeReaderArray<ShipMCTrack> tracks(reader, "MCTrack");
    TTreeReaderArray<EmulsionDetPoint> emulsionhits(reader, "EmulsionDetPoint");

    Long64_t nevents = reader.GetEntries();
    cout << "Number of events: " << nevents << endl;

    // output
    TFile* output_file = TFile::Open(
        "/eos/experiment/sndlhc/users/viboccia/Vertexing_Tests/MC_True/b000021/b000021.0.0.0.trk.root",
        "RECREATE"
    );

    // FEDRA setup
    EdbScanCond* scancond = new EdbScanCond();
    scancond->SetDefault();
    scancond->SetDegrad(100);
    scancond->SetSigma0(1, 1, 0.0015, 0.0015);

    EdbDataProc* dproc = new EdbDataProc();
    EdbPVRec* gAli = dproc->PVR();
    gAli->SetScanCond(scancond);

    TMatrixD temp_cov_matrix(5,5);

    float xem=0, yem=0, zem=0, tx=0, ty=0;
    int ntrk = 0;

    // ===================== EVENT LOOP =====================
    for (int i = 0; i < nevents; i++) {

        if (i % 1000 == 0)
            cout << "processing event " << i << " / " << nevents << endl;

        reader.SetEntry(i);

        // one FEDRA track per MC trackID
        std::map<int, EdbTrackP*> trackMap;

        // ========== EMULSION HIT LOOP ==========
        for (const EmulsionDetPoint& emupoint : emulsionhits) {

            int trackID = emupoint.GetTrackID();
            if (trackID < 0) continue;

            int motherID = tracks[trackID].GetMotherId();
            if (motherID != 0) continue;   // only primaries

            int detID   = emupoint.GetDetectorID();
            int plateID = detID - 21000;

            // --- coordinates ---
            if (USE_LOCAL_BRICK_COORDINATES) {

                double globalpos[3] = {
                    emupoint.GetX(),
                    emupoint.GetY(),
                    emupoint.GetZ()
                };
                double localpos[3] = {0,0,0};

                emureader.GetLocalPosition(detID, globalpos, localpos);

                xem = localpos[0];
                yem = localpos[1];
                zem = localpos[2];

            } else {

                xem = emupoint.GetX() * 1e4 + 473000;
                yem = emupoint.GetY() * 1e4 - 158000;
                
                int plateID = detID - 21000;

                // Z position in FEDRA units (μm)
                const float dz_plate = -1315.0;
                const int   refPlate = 60;
                zem = (refPlate - plateID) * dz_plate;

                tx = emupoint.GetPx() / emupoint.GetPz();
                ty = emupoint.GetPy() / emupoint.GetPz();
            }

            

            // ---------- get or create track ----------
            EdbTrackP* track = nullptr;

            if (trackMap.find(trackID) == trackMap.end()) {

                track = new EdbTrackP();
                track->SetP(10);
                track->SetM(0.139);
                track->SetMC(i, trackID);

                trackMap[trackID] = track;
                

            } else {
                track = trackMap[trackID];
            }

            // ---------- create segment ----------
            EdbSegP* seg = new EdbSegP();

            seg->SetX(xem);
            seg->SetY(yem);
            seg->SetZ(zem);
            seg->SetTX(tx);
            seg->SetTY(ty);
            seg->SetPlate(plateID);
            seg->SetPID(plateID - 1);
            seg->SetMC(i, trackID);
            seg->SetFlag(999);
            seg->SetW(10);
            seg->SetP(10);
            seg->SetID(track->ID());

            scancond->FillErrorsCov(tx, ty, temp_cov_matrix);
            seg->SetCOV(temp_cov_matrix);

            track->AddSegment(seg);
        }

        // ========== FINALIZE TRACKS ==========
        for (auto& it : trackMap) {

            EdbTrackP* tr = it.second;

            if (tr->N() < 2) continue;   // mandatory for vertexing

            tr->SetID(ntrk);
            tr->SetTrack(ntrk);
            tr->SetSegmentsTrack(ntrk);
            tr->SetCounters();
            //tr->FitTrackKFS(false, 3504);
            //tr->PrintNice();

            tr->SetX(tr->GetSegmentFirst()->X()); tr->SetY(tr->GetSegmentFirst()->Y()); tr->SetZ(tr->GetSegmentFirst()->Z());
            tr->SetTX(tr->GetSegmentFirst()->TX()); tr->SetTY(tr->GetSegmentFirst()->TY()); tr->SetW(tr->GetSegmentFirst()->W()); tr->SetMC(i, ntrk);
            tr->SetFlag(tr->GetSegmentFirst()->Flag());
            tr->SetP(10); tr->SetM(0.139);

            tr->FitTrackKFS(false, 3504);
            
            //cout << " here " << tr->GetSegmentFirst()->X() << endl;

            tr->PrintNice();

            gAli->AddTrack(tr);

            ntrk++;
        }

        // stop after first event (as in your original code)
        break;
    }

    dproc->MakeTracksTree(gAli);
}
