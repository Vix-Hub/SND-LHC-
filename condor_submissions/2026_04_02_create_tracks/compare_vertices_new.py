import ROOT as r 
import argparse
import fedrarootlogon
import math

def distance_track_vertex(trk_x, trk_y, trk_z, trk_tx, trk_ty, #python translation of GetImp from EdbVertex
                          vtx_vx, vtx_vy, vtx_vz):
    # vector from track reference point to vertex
    dx = vtx_vx - trk_x
    dy = vtx_vy - trk_y
    dz = vtx_vz - trk_z

    # numerator: |d × u|^2
    nom = (
        (dx * trk_ty - dy * trk_tx)**2 +
        (dy - dz * trk_ty)**2 +
        (dz * trk_tx - dx)**2
    )

    # denominator: |u|^2
    denom = trk_tx**2 + trk_ty**2 + 1.0

    return math.sqrt(nom / denom)


# simple script to parse a vertex TTree and identify interactions based on some cuts
parser = argparse.ArgumentParser( description="Parse a vertex TTree and identify interactions")

parser.add_argument("brickID", type=int, help="Brick ID")
parser.add_argument("eventID", type=int, help="Event ID")
args = parser.parse_args()

brickID = args.brickID
eventID = args.eventID

output_file_name = "b" + str(brickID).zfill(6) + ".0.0." +str(eventID)+ ".vtx_comp.root"
vtx_file_name = "b" + str(brickID).zfill(6) + ".0.0." +str(0)+ ".vtx.root"
trk_file_name = "b" + str(brickID).zfill(6) + ".0.0." +str(0)+ ".trk.root"

trkfile = r.TFile(trk_file_name, "READ")
tracks = trkfile.Get("tracks")
N_tracks = tracks.GetEntries()
tup = trkfile.Get("tup")

tup.GetEntry(0)
true_vertex_info = [tup.vx, tup.vy, tup.vz, tup.n]

vtxfile = r.TFile(vtx_file_name, "READ")
vtx = vtxfile.Get("vtx")

N_vtx = vtx.GetEntries() # number of reconstructed vertices 
vID_max_multi = -99
max_multi = -99
measured_vertex_info = []
mc_trackIDs_invertex = []
vflag, vprob = 0, 0
v_max_aperture = 0

for i in range(N_vtx): 
    vtx.GetEntry(i)

    for j in range(vtx.n):
        if (not (vtx.MCTrackID[j] in mc_trackIDs_invertex)):
            mc_trackIDs_invertex.append(vtx.MCTrackID[j])

    print(mc_trackIDs_invertex)

    if (vtx.n > max_multi): # use the reconstructed vertex with largest multiplicity to compare
        max_multi = vtx.n
        vID_max_multi = vtx.vID
        measured_vertex_info = [vtx.vx, vtx.vy, vtx.vz, vtx.n]
        vflag = vtx.flag
        vprob = vtx.probability
        v_max_aperture = vtx.maxaperture

output_file = r.TFile(output_file_name, "RECREATE")
tup = r.TNtuple("tup", " Info about reco vertex (residuals wrt true vertex, multiplicity)", "dx:dy:dz:n_true:n:evID:n_vtx_reco:vflag:vprob:maxaperture")
tup2 = r.TNtuple("tup2", " Info about tracks not connected to any vertex", "evID:trkID:x:y:z:tx:ty:imp1:imp2:p:pdg")
tup3 = r.TNtuple("tup3", " Info about tracks connected to a vertex", "evID:trkID:x:y:z:tx:ty:imp1:imp2:p:pdg")

tup.Fill(measured_vertex_info[0] - true_vertex_info[0], measured_vertex_info[1] - true_vertex_info[1], measured_vertex_info[2] - true_vertex_info[2], true_vertex_info[3], measured_vertex_info[3], eventID, N_vtx, vflag, vprob, v_max_aperture)

# check missing tracks info
for itrk in range(N_tracks):
    tracks.GetEntry(itrk)
    #print(tracks.s[0].MCTrack())

    distances_3d, distances_2d = [], []

    trk_x, trk_y, trk_z = tracks.s[0].X(), tracks.s[0].Y(), tracks.s[0].Z()
    trk_tx, trk_ty = tracks.s[0].TX(), tracks.s[0].TY()

    for i in range(N_vtx): 
        vtx.GetEntry(i)

        vtx_vx, vtx_vy, vtx_vz = vtx.vx, vtx.vy, vtx.vz

        dz = trk_z - vtx_vz
        dx = trk_x + dz*trk_tx - vtx_vx
        dy = trk_y + dz*trk_ty - vtx_vy

        distances_3d.append(distance_track_vertex(trk_x, trk_y, trk_z, trk_tx, trk_ty, vtx_vx, vtx_vy, vtx_vz))
        distances_2d.append(math.sqrt(dx**2 + dy**2))
    
    if ( not (tracks.s[0].MCTrack() in mc_trackIDs_invertex )):
        #print( " Track " + str(tracks.s[0].MCTrack()) + " is not connected to any vertex ")
        tup2.Fill(eventID, tracks.s[0].MCTrack(), trk_x, trk_y, trk_z, trk_tx, trk_ty, min(distances_3d), min(distances_2d), tracks.s[0].P(), tracks.s[0].Aid(0))
    else:
        tup3.Fill(eventID, tracks.s[0].MCTrack(), trk_x, trk_y, trk_z, trk_tx, trk_ty, min(distances_3d), min(distances_2d), tracks.s[0].P(), tracks.s[0].Aid(0))


output_file.cd()
tup.Write()
tup2.Write()
tup3.Write()
output_file.Close()