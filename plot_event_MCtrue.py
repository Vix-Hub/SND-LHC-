import ROOT
ROOT.gROOT.SetBatch(True) 
import argparse

# /eos/user/v/viboccia/SND@LHC/code/Vertex_Sample_MCTrue/plot_event_MCtrue.py

parser = argparse.ArgumentParser( description="Parse a vertex TTree and identify interactions")

parser.add_argument("eventID", type=int, help="Event ID ( = entry of MC true file)")
parser.add_argument("folderID", type=int, help="Folder ID ( = file of MC true)")
args = parser.parse_args()

event_number = args.eventID
folderID = args.folderID

# --- Open file ---
file = ROOT.TFile.Open("/eos/experiment/sndlhc/users/dancc/NUSIM/numu_inBrick21/"+str(folderID)+"/sndLHC.Genie-TGeant4.root")
tree = file.Get("cbmsim")

# --- Load PDG database ---
pdgDB = ROOT.TDatabasePDG.Instance()

# --- Select event ---
tree.GetEntry(event_number)

emulsion = tree.EmulsionDetPoint
mctracks = tree.MCTrack

# --- Graphs (scatter, no binning) ---
g1 = ROOT.TGraph()
g2 = ROOT.TGraph()

g1.SetMarkerStyle(20)
g1.SetMarkerSize(0.6)

g2.SetMarkerStyle(20)
g2.SetMarkerSize(0.6)

n1 = 0
n2 = 0

# --- Loop ---
for point in emulsion:

    trackID = point.GetTrackID()
    if trackID < 0:
        continue
    if trackID >= len(mctracks):
        continue

    track = mctracks[trackID]

    # MotherID == 0
    if track.GetMotherId() != 0:
        continue

    z = point.GetZ()
    y = point.GetY()

    g1.SetPoint(n1, z, y)
    n1 += 1

    # Charged only
    particle = pdgDB.GetParticle(track.GetPdgCode())
    if particle and particle.Charge() != 0:
        g2.SetPoint(n2, z, y)
        n2 += 1

# --- Canvas 1 ---
c1 = ROOT.TCanvas("c1","MotherID==0",800,600)
g1.SetTitle("Event {} ; Z ; Y".format(event_number))
g1.Draw("AP")   # A = axis, P = points
c1.SaveAs("event{}_mother0.png".format(event_number))

# --- Canvas 2 ---
c2 = ROOT.TCanvas("c2","MotherID==0 & Charged",800,600)
g2.SetTitle("Event {} (Charged only) ; Z ; Y".format(event_number+100*(folderID-1)))
g2.Draw("AP")
c2.SaveAs("event{}_mother0_charged.png".format(event_number+100*(folderID-1)))

print("Done.")
