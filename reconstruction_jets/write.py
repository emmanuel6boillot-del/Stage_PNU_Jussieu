import uproot
import awkward as ak
import numpy as np
import uproot
import matplotlib.pyplot as plt
from pprint import pprint as print
from matplotlib.ticker import MaxNLocator
# Select file
INPUT_FILE = (
    "/home/eboillot/lzt_runs/jets/jets.HIT.root" # remplacer par le chemin d’accès du fichier d’intérêt
)

# Read file
root_file = uproot.open(INPUT_FILE)
tree = root_file["CollectionTree"]
eta_layers = tree["CaloHitContainer_Hits.eta"].array(library="np")
eta = np.concatenate(eta_layers)

phi_layers = tree["CaloHitContainer_Hits.phi"].array(library="np")
phi = np.concatenate(phi_layers)
edep_raw = tree["CaloHitContainer_Hits.edep"].array(library="np")
edep = np.array([
    np.sum(np.asarray(hit))
    for event in edep_raw
    for hit in event
])
def four_vector(edep_sum, eta, phi):
    """
    Reconstructs the energy-momentum 4-vectors.
    """
    E = edep_sum
    pT = E / np.cosh(eta)

    return np.array([
        E,
        pT*np.cos(phi),
        pT*np.sin(phi),
        E*np.tanh(eta),
    ])
    
p4 = four_vector(edep, eta,phi)
p4_nonzero = p4[:, np.any(p4 != 0, axis=0)]
N = p4_nonzero.shape[1]
f = open("qv_100_jets.txt", "x")
for j in range(N):
    f.write(str(p4_nonzero[1,j]) +","+str(p4_nonzero[2,j]) +","+str(p4_nonzero[3,j]) +","+str(p4_nonzero[0,j])+"\n")
f.close()

