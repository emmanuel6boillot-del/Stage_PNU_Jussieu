#include "fastjet/ClusterSequenceArea.hh"
#include "fastjet/ClusterSequence.hh"
#include "fastjet/PseudoJet.hh"
#include <sstream>
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
using namespace fastjet;
using namespace std;
int main () {
vector<PseudoJet> particles;
// Create a text string, which is used to output the text file
string myText;

// Read from the text file
ifstream MyReadFile("quadrivectors_1_evnmt.txt");

// Use a while loop together with the getline() function to read the file line by line
while (getline (MyReadFile, myText)) {
  // Output the text from the file
  stringstream ss(myText);
  string part;
  vector<double> words;
  while (getline(ss, part, ',')) {
  words.push_back(stod(part));
}
  particles.push_back(PseudoJet(words[0],words[1],words[2],words[3]));
}

// Close the file
MyReadFile.close();
JetDefinition jet_def(antikt_algorithm, 0.4);

// 2. Configurer les ghosts (rapidité max et aire par ghost)
double ghost_maxrap = 5.0; // Doit couvrir la rapidité de vos particules + R
GhostedAreaSpec area_spec(ghost_maxrap);

// 3. Créer la définition d'aire (active_area ou active_area_explicit_ghosts)
AreaDefinition area_def(active_area_explicit_ghosts, area_spec);

// 4. Exécuter le clustering avec ajout automatique des ghosts
ClusterSequenceArea clust_seq(particles, jet_def, area_def);
double ptmin = 1;
vector<PseudoJet> jets = sorted_by_pt(clust_seq.inclusive_jets(ptmin));

// Accéder à l'aire d'un jet
for (const auto& jet : jets) {
    cout << "pT: " << jet.pt() << " | Aire: " << jet.area() << endl;
    }

// Create and open a text file
ofstream MyFile("Zee_from_hits_evnmt.txt"); //remplacer par le com que vous voulez donner au fichier ou seront stockés les jets

// Write to the file
MyFile << " pt y phi" << endl;
for (unsigned i = 0; i < jets.size(); i++) {
MyFile << "jet " << i << ": "<< jets[i].perp() << " "
<< jets[i].rap() << " " << jets[i].phi() << endl;
vector<PseudoJet> constituents = jets[i].constituents();
for (unsigned j = 0; j < constituents.size(); j++) {
MyFile << " constituent " << j << "’s pt: "<< constituents[j].perp() << endl;
}
}
// Close the file
MyFile.close(); 
cout << " pt y phi" << endl;
}

