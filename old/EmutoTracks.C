#include "ShipMCTrack.h"
#include "EmulsionDetPoint.h"
#include "TGeoManager.h"

#define USE_LOCAL_BRICK_COORDINATES 0
#define ONLY_FIRST_SEGMENT 1

// root -l /eos/user/v/viboccia/SND@LHC/code/Vertex_Sample_MCTrue/EmutoTracks.C

void EmutoTracks(){

    cout << " --- importing geometry --- " << endl;
    if (!gGeoManager) new TGeoManager("sndgeo", "SND@LHC geometry");
    gGeoManager->Import("/eos/experiment/sndlhc/users/dancc/NUSIM/numu_inBrick21/1/geofile_full.Genie-TGeant4.root"); 

    cout << " --- opening file --- " << endl;

    TFile* input_file = TFile::Open("/eos/experiment/sndlhc/users/dancc/NUSIM/numu_inBrick21/1/sndLHC.Genie-TGeant4.root", "READ");
    EmulsionDet emureader;

    // reading the simulation tree
    TTreeReader reader("cbmsim", input_file);
    TTreeReaderArray<ShipMCTrack> tracks(reader, "MCTrack");
    TTreeReaderArray<EmulsionDetPoint> emulsionhits(reader, "EmulsionDetPoint");

    Long64_t nevents = reader.GetEntries();
    cout << "Number of events: " << nevents << endl;

    // output
    TFile* output_file = TFile::Open("/eos/experiment/sndlhc/users/viboccia/Vertexing_Tests/MC_True/b000021/b000021.0.0.0.trk.root", "RECREATE");

    TTree *tracks_new = new TTree();
    EdbSegP *trk_new=0;
    TClonesArray *segments_new = new TClonesArray("EdbSegP");
    TClonesArray *fitted_segments_new = new TClonesArray("EdbSegP");

    int nseg_new=0, trid_new=0, npl_new=0, n0=0;
    float xv=0, yv=0, w=0;
    tracks_new->Branch("trid", &trid_new, "trid/I"); 
    tracks_new->Branch("nseg", &nseg_new, "nseg/I"); 
    tracks_new->Branch("npl", &npl_new, "npl/I");
    tracks_new->Branch("n0",&n0,"n0/I");
    tracks_new->Branch("xv",&xv,"xv/F");
    tracks_new->Branch("yv",&yv,"yv/F");
    tracks_new->Branch("w",&w,"w/F");
    tracks_new->Branch("t.","EdbSegP",&trk_new,32000,99); 

    tracks_new->Branch("s", &segments_new); 
    tracks_new->Branch("sf", &fitted_segments_new); 

    //ScanSetCond
    EdbScanCond* scancond = new EdbScanCond();
    scancond->SetDefault();
    scancond->SetDegrad(100); 
    scancond->SetSigma0(1, 1, 0.0015, 0.0015); //to check

    TMatrixD temp_cov_matrix = TMatrixD(5,5);
    float xem=0, yem=0, zem=0, tx=0, ty=0;
    int ntrk = 0;

    for (int i = 0; i < nevents; i++){

        if (i%1000==0) cout<<"processing event "<<i<<" out of "<<nevents<<endl;
        reader.SetEntry(i);
        int inECCevent = i;
        int current_trackID = -99;
        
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

            int plateID = detID - 21000;
            int pdgcode = emupoint.PdgCode();
            if (motherID == 0) { 
                
                if (ONLY_FIRST_SEGMENT && trackID == current_trackID) continue;
                //cout << " det ID " << detID << " plate ID " << plateID <<  endl;

                if (USE_LOCAL_BRICK_COORDINATES) {

                    double globalpos[3] = {emupoint.GetX(),emupoint.GetY(),emupoint.GetZ()};
                    double localpos[3] = {0,0,0};

                    emureader.GetLocalPosition(detID, globalpos, localpos);

                    xem = localpos[0];
                    yem = localpos[1];
                    zem = localpos[2];

                    cout << " here using local coordinates " << endl;
                } else {

                    xem = emupoint.GetX();
                    yem = emupoint.GetY();

                    //cout << " Here for new track: emupoint.GetX() " << xem << " emupoint.GetY() " << yem << endl;

                    xem = xem* 1E+4 + 473000;
                    yem = yem* 1E+4 - 158000; 

                }

                EdbSegP* seg_new = new EdbSegP();
                
                //zem = tracks[trackID].GetStartZ();
                //zem = (emupoint.GetZ() - 311.616658) * 1e4;
                zem = -13150.00;

                tx = emupoint.GetPx()/emupoint.GetPz();
                ty = emupoint.GetPy()/emupoint.GetPz();

                //cout << " Here for new track: emupoint.GetTX() " << tx << " emupoint.GetTY() " << ty << endl;

                seg_new->SetX(xem); seg_new->SetY(yem); seg_new->SetZ(zem);
                seg_new->SetTX(tx); seg_new->SetTY(ty); 
                seg_new->SetPlate(plateID);
                seg_new->SetPID(plateID-1);
                seg_new->SetMC(i, trackID);
                seg_new->SetFlag(pdgcode);
                seg_new->SetProb(1.);
                seg_new->SetChi2(1.);

                //cout << " here setting x, y, z: " << xem << " " << yem << " " << zem << " plate " << plateID << " track " << trackID << " event " << i << " pdgcode " << pdgcode << endl; 
                cout << endl;
                
                seg_new->SetW(10);
                seg_new->SetFlag(999); seg_new->SetID(ntrk); seg_new->SetP(10);

                scancond->FillErrorsCov(tx, ty, temp_cov_matrix);

                cout << " TX " << tx << " TY " << ty << endl;
                //temp_cov_matrix.Print();

                seg_new->SetCOV(temp_cov_matrix);
                //seg_new->Print();

                //seg_new->SetErrors0();

                EdbSegP* segf_new = new EdbSegP();
                segf_new->SetX(xem); segf_new->SetY(yem); segf_new->SetZ(zem);
                segf_new->SetTX(tx); segf_new->SetTY(ty); //segf_new->SetW(10);
                segf_new->SetFlag(999); segf_new->SetID(ntrk); segf_new->SetPlate(plateID);
                segf_new->SetP(10);
                segf_new->SetCOV(temp_cov_matrix);
                segf_new->SetProb(1.);
                segf_new->SetChi2(1.);
                segf_new->SetPID(plateID-1);
                //segf_new->SetErrors0(); 

                new((*segments_new)[0]) EdbSegP(*seg_new);
                new((*fitted_segments_new)[0]) EdbSegP(*segf_new);

                nseg_new = 1;

                EdbTrackP *new_trk = new EdbTrackP();
                new_trk->SetCOV(seg_new->COV());
                //new_trk->SetErrors0();
                new_trk->SetID(ntrk);
                new_trk->SetTrack(trid_new);
                new_trk->SetP(10);
                new_trk->SetM(0.139);
                new_trk->AddSegment((EdbSegP*)seg_new);
                new_trk->AddSegmentF((EdbSegP*)segf_new);
                new_trk->SetSegmentsTrack(new_trk->ID()); //track segments association
                new_trk->SetCounters();	
                //trk_new->ForceCOV(new_trk->COV());

                //cout << " new_trk Get Segment X " << new_trk->GetSegmentFirst()->X() << endl; 

                new_trk->Print();

                trk_new->Copy(*new_trk->GetSegment(0));
                //trk_new->Print();

                //cout << " trk_new X " << trk_new->X() << endl;

                trk_new->SetVid( 0, tracks_new->GetEntries() ); 
                trid_new = ntrk;
                
                tracks_new->Fill();
                segments_new->Clear();
                fitted_segments_new->Clear();
                seg_new->Clear();
                segf_new->Clear();

                ntrk++;


                if (ONLY_FIRST_SEGMENT) current_trackID = trackID;
            
            }

        }

        cout << " here for event " << i << endl;
        
        break;

    }

    output_file->cd();
    tracks_new->Write("tracks");
    output_file->Close();

}
