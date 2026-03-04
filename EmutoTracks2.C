#include "ShipMCTrack.h"
#include "EmulsionDetPoint.h"
#include "TGeoManager.h"

#define USE_LOCAL_BRICK_COORDINATES 1
#define ONLY_FIRST_SEGMENT 1
#define DEBUG_PRINTS 0
#define USE_MOMENTUM 1

#define DO_DEBUG 0
#define DEBUG_EVENT_NUMBER 86 //MC True numbering

// root -l '/eos/user/v/viboccia/SND@LHC/code/Vertex_Sample_MCTrue/EmutoTracks2.C(0)'

#include "TDatabasePDG.h"
#include "TParticlePDG.h"

void EmutoTracks2(int folder_number=0){

    TDatabasePDG *pdgDB = TDatabasePDG::Instance();

    cout << " --- importing geometry --- " << endl;
    if (!gGeoManager) new TGeoManager("sndgeo", "SND@LHC geometry");
    gGeoManager->Import(Form("/eos/experiment/sndlhc/users/dancc/NUSIM/numu_inBrick21/%i/geofile_full.Genie-TGeant4.root", folder_number+1)); 

    cout << " --- opening file --- " << Form("/eos/experiment/sndlhc/users/dancc/NUSIM/numu_inBrick21/%i/sndLHC.Genie-TGeant4.root", folder_number+1) << endl;

    TFile* input_file = TFile::Open(Form("/eos/experiment/sndlhc/users/dancc/NUSIM/numu_inBrick21/%i/sndLHC.Genie-TGeant4.root", folder_number+1), "READ");
    EmulsionDet emureader;

    // reading the simulation tree
    TTreeReader reader("cbmsim", input_file);
    TTreeReaderArray<ShipMCTrack> tracks(reader, "MCTrack");
    TTreeReaderArray<EmulsionDetPoint> emulsionhits(reader, "EmulsionDetPoint");

    Long64_t nevents = reader.GetEntries();
    cout << "Number of events: " << nevents << endl;

    // needed variables
    float xem=0, yem=0, zem=0, tx=0, ty=0;
    int ntrk = 0;

    const float dz_plate = -1315.0; // manually setting segments Z (tracking is skipped for now)
    const int   refPlate = 60;

    EdbScanCond* scancond = new EdbScanCond();
    scancond->SetDefault();
    scancond->SetDegrad(1); 
    scancond->SetSigma0(1, 1, 0.0015, 0.0015); //to check

    EdbDataProc *dproc = new EdbDataProc(); // FEDRA containers 
    EdbPVRec     *gAli=dproc->PVR();
    gAli->SetScanCond(scancond);
    TString file_name;

    for (int i = 0; i < nevents; i++){

        if (i != DEBUG_EVENT_NUMBER && DO_DEBUG) continue;

        file_name = Form("./b000021.0.0.%d.trk.root", i + 1 + folder_number*100); //this corresponds to MC Event 
        
        reader.SetEntry(i);
        int inECCevent = i;
        int current_trackID = -99;
        double true_vertex_position[3] = {0, 0, 0};
        int true_multi = 0;
        
        //loop into MCPoints
        for (const EmulsionDetPoint& emupoint:emulsionhits){   
            bool savehit = true; 
            
            float momentum = TMath::Sqrt(pow(emupoint.GetPx(),2) + pow(emupoint.GetPy(),2) + pow(emupoint.GetPz(),2));
            int detID = emupoint.GetDetectorID();
            int trackID = emupoint.GetTrackID();
            float eloss = emupoint.GetEnergyLoss();

            int motherID;
            if (trackID >= 0) motherID = tracks[trackID].GetMotherId();
            else motherID = -2; //hope I do not see them

            int plateID = detID - 21000; // simple conversion
            int pdgcode = emupoint.PdgCode();
            
            TParticlePDG *p = pdgDB->GetParticle(pdgcode);
            int charge = 0;

            if ((TDatabasePDG::Instance()->GetParticle(pdgcode))!=NULL) charge = int(TDatabasePDG::Instance()->GetParticle(pdgcode)->Charge()/3);

            if (motherID == 0 && abs(charge) > 0) { 
                
                if (ONLY_FIRST_SEGMENT && trackID == current_trackID) continue;

                cout << " pdgcode " << pdgcode << " charge " << charge << endl;

                cout << " plate ID, detID  " << plateID << " " << detID << endl;

                cout << " current track ID " << current_trackID << endl;
                cout<< endl;

                double globalpos[3] = {tracks[trackID].GetStartX(),tracks[trackID].GetStartY(), tracks[trackID].GetStartZ()}; //using MCTrack to find the true vertex position
                if (DEBUG_PRINTS) cout << " Using Get Start Z = " << tracks[trackID].GetStartZ() << endl;
                double localpos[3] = {0,0,0};

                emureader.GetLocalPositionBrick(detID, globalpos, localpos);
                if (true_vertex_position[0] != localpos[0]) {true_vertex_position[0] = localpos[0]; true_vertex_position[1] = localpos[1]; true_vertex_position[2] = localpos[2];} //calculated multiple times per event but should not change
                true_multi++;

                if (DEBUG_PRINTS)  { 
                    cout << " True Vertex Z Y X: " << localpos[2] << " " << localpos[1] << " " << localpos[0] << endl;
                    float zem2 = (tracks[trackID].GetStartZ() - 311.616658) * 1e4;
                    cout << " Without GetLocalPosition: " << zem2 << endl;
                    cout << endl; 
                }

                tx = emupoint.GetPx()/emupoint.GetPz();
                ty = emupoint.GetPy()/emupoint.GetPz();

                if (USE_LOCAL_BRICK_COORDINATES) {

                    double globalpos[3] = {emupoint.GetX(),emupoint.GetY(),emupoint.GetZ()};
                    double localpos[3] = {0,0,0};

                    emureader.GetLocalPosition(detID, globalpos, localpos); //notice that the function is different
                    xem = localpos[0];
                    yem = localpos[1];

                    if (DEBUG_PRINTS) cout << " Angles before TX, TY: " << tx << " " << ty << endl;

                    double globalang[3] = {tx, ty, 1};
                    double localang[3] = {0,0,0};
                    emureader.GetLocalAngles(detID, globalang, localang);

                    if (DEBUG_PRINTS) cout << " Angles after TX, TY: " << localang[0] << " " << localang[1] << endl;
                    tx = localang[0]; ty = localang[1];

                } else {

                    xem = emupoint.GetX();
                    yem = emupoint.GetY();

                    xem = xem* 1E+4 + 473000;
                    yem = yem* 1E+4 - 158000; 

                }

                zem = (refPlate - plateID) * dz_plate;

                // build segment 
                EdbSegP* seg_new = new EdbSegP();

                seg_new->SetX(xem); seg_new->SetY(yem); seg_new->SetZ(zem);
                seg_new->SetTX(tx); seg_new->SetTY(ty); 
                seg_new->SetPlate(plateID); seg_new->SetPID(plateID-1);
                seg_new->SetMC(i, trackID); seg_new->SetFlag(999);
                seg_new->SetW(70 + charge); seg_new->SetID(ntrk); 
                seg_new->SetAid(pdgcode, 0);
                if (USE_MOMENTUM) seg_new->SetP(momentum);
                else seg_new->SetP(10);
                scancond->FillErrorsCov(tx, ty, temp_cov_matrix);
                seg_new->SetCOV(temp_cov_matrix);

                EdbTrackP* newtrack = new EdbTrackP();
                newtrack->AddSegment(seg_new);
                if (USE_MOMENTUM) {newtrack->SetP(momentum); newtrack->SetM(p->Mass());}
                else { newtrack->SetP(10); newtrack->SetM(0.139); }
                newtrack->SetCounters();
                newtrack->SetCOV(seg_new->COV());
                newtrack->SetID(ntrk); newtrack->SetTrack(ntrk);
                newtrack->SetSegmentsTrack(ntrk);

                newtrack->SetX(seg_new->X()); newtrack->SetY(seg_new->Y()); newtrack->SetZ(seg_new->Z());
                newtrack->SetTX(tx); newtrack->SetTY(ty); newtrack->SetW(seg_new->W()); newtrack->SetMC(i, trackID);
                newtrack->SetFlag(seg_new->Flag());
                newtrack->SetAid(pdgcode, 0);

                newtrack->FitTrackKFS(false, 3504);
                //newtrack->Print();

                gAli->AddTrack(newtrack);
                ntrk++;

                if (ONLY_FIRST_SEGMENT) current_trackID = trackID;
            
            }

        }

        cout << " here for event " << i << endl;

        dproc->MakeTracksTree(gAli, file_name.Data());
        gAli->eTracks->Clear();

        // add ausiliary tuple to store true information
        TFile* tracks_file = TFile::Open(file_name.Data(), "UPDATE");
        TNtuple* tup = new TNtuple("tup", "True Vertex Position", "vx:vy:vz:n");
        tup->Fill(true_vertex_position[0], true_vertex_position[1], true_vertex_position[2], true_multi);
        tracks_file->cd();
        tup->Write();
        tracks_file->Close();
        
        //if (i > 30) break;

    }

}
