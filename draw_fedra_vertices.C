//root -l '/eos/user/v/viboccia/SND@LHC/code/Vertex_Sample_MCTrue/draw_fedra_vertices.C(1)'

void draw_fedra_vertices(int file_number=1) {

    TString file_name; 
    file_name = Form("./b000021.0.0.%d.vtx.root", file_number);

    EdbScanProc* sproc = new EdbScanProc();
    EdbDataProc* dproc = new EdbDataProc();

    EdbPVRec* gAli = new EdbPVRec();
    EdbScanCond* scancond = new EdbScanCond();

    scancond->SetSigma0(1, 1, 0.0015, 0.0015);
    scancond->SetDegrad(1);

    gAli->SetScanCond(scancond);
    EdbVertexRec* vrec = new EdbVertexRec();
    vrec->SetPVRec(gAli);

    vrec->eDZmax = 3000.; vrec->eProbMin=0.01; vrec->eImpMax=3.5;
    vrec->eUseMom = 0; vrec->eUseSegPar = 1; 
    vrec->eQualityMode = 0;
    
    EdbDataProc* proc = new EdbDataProc();
    proc->ReadVertexTree(*vrec, file_name, "");

    TObjArray *tarr = new TObjArray();
    TObjArray *varr = new TObjArray();
    EdbTrackP *t1 = 0;
    EdbVertex *v = 0;

    int nv = vrec->Nvtx();
    for (int i=0; i < nv; i++) {
        v = (EdbVertex*)(vrec->eVTX->At(i));
        int n_tracks = v->N();

        varr->Add(v);

        cout << " Adding vertex " << v->ID() << " with flag " << v->Flag() << " N = " << v->N() << endl;

        for (int j=0; j < n_tracks; j++) {
            t1 = v->GetTrack(j);
            tarr->Add(t1);
        }
    }

    cout << " --- Drawing --- " << endl;
    
    const char *dsname="display-v";
    EdbDisplay   *ds=0;
    ds = EdbDisplay::EdbDisplayExist(dsname);
    if(!ds)  ds=new EdbDisplay(dsname,-300000.,100000.,-300000.,100000.,-80000., 0.);
    ds->SetVerRec(vrec);
    ds->SetArrTr( tarr );
    printf("%d tracks to display\n", tarr->GetEntries() );

    ds->SetArrV(varr);
     printf("%d vertices to display\n", varr->GetEntries() );

    ds->GuessRange(500, 500, 2000);

    ds->SetDrawTracks(4);
    ds->SetDrawVertex(1);
    ds->Draw();


}




