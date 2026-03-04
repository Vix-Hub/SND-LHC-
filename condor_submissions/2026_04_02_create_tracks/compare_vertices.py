import ROOT as r 
import argparse
import fedrarootlogon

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
tup = trkfile.Get("tup")

tup.GetEntry(0)
true_vertex_info = [tup.vx, tup.vy, tup.vz, tup.n]

vtxfile = r.TFile(vtx_file_name, "READ")
vtx = vtxfile.Get("vtx")

vtx.GetEntry(0)
measured_vertex_info = [vtx.vx, vtx.vy, vtx.vz, vtx.n]

output_file = r.TFile(output_file_name, "RECREATE")
tup = r.TNtuple("tup", "", "dx:dy:dz:n_true:n:evID")

tup.Fill(measured_vertex_info[0] - true_vertex_info[0], measured_vertex_info[1] - true_vertex_info[1], measured_vertex_info[2] - true_vertex_info[2], true_vertex_info[3], measured_vertex_info[3], eventID)

output_file.cd()
tup.Write()
output_file.Close()