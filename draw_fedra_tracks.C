//root -l '/eos/user/v/viboccia/SND@LHC/code/Vertex_Sample_MCTrue/draw_fedra_tracks.C(1)'

void draw_fedra_tracks(int file_number=1) {

    TString file_name; 
    file_name = Form("./b000021.0.0.%d.trk.root", file_number);

    TObjArray *tarr = new TObjArray();
    EdbTrackP *t1 = 0;

    cout << " Opening file " << file_name.Data() << endl;

    TFile* trkfile = TFile::Open(file_name.Data(), "READ");
    TTree* tracks = (TTree*)trkfile->Get("tracks");

    // setting branches 
    int nseg=0, npl=0;
    EdbSegP *trk=0;
    TClonesArray *segments = new TClonesArray("EdbSegP",100);
    TClonesArray *fittedsegments = new TClonesArray("EdbSegP",100);
    
    tracks->SetBranchAddress("nseg",&nseg);
    tracks->SetBranchAddress("npl",&npl);
    tracks->SetBranchAddress("t.",&trk);
    tracks->SetBranchAddress("s",&segments);
    tracks->SetBranchAddress("sf",&fittedsegments);

    EdbSegP* seg = new EdbSegP(); 
    EdbSegP* segf = new EdbSegP();
    
    int n_tracks = tracks->GetEntriesFast();

    for (int itrk = 0; itrk < n_tracks; itrk ++) {

        tracks->GetEntry(itrk);
           
        //temporary object for reading the file and building EdbTrackP
        EdbTrackP * temptrack = new EdbTrackP();
        
        for (int i = 0; i< nseg; i++){
            temptrack->SetID(trk->ID());
            seg = (EdbSegP*)segments->At(i);
            segf = (EdbSegP*)fittedsegments->At(i);
            seg->SetDZ(300);
            segf->SetDZ(300);

            temptrack->AddSegment(new EdbSegP(((EdbSegP)(*seg))));
            temptrack->AddSegmentF(new EdbSegP(((EdbSegP)(*segf))));
            temptrack->SetSegmentsTrack(temptrack->ID()); //track segments association
            temptrack->SetCounters();
        }

		tarr->Add(temptrack);
    }

    cout << " --- Drawing --- " << endl;
    
    const char *dsname="display-v";
    EdbDisplay   *ds=0;
    ds = EdbDisplay::EdbDisplayExist(dsname);
    if(!ds)  ds=new EdbDisplay(dsname,-300000.,100000.,-300000.,100000.,-80000., 0.);
    ds->SetArrTr( tarr );
    printf("%d tracks to display\n", tarr->GetEntries() );

    ds->GuessRange(500, 500, 2000);

    ds->SetDrawTracks(4);
    ds->Draw();

}

