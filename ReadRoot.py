# ReadRoot.py
#
# PyROOT helpers to load the trees of a simulation output file into Python
# lists, e.g.
#     trees = read_file("output_100000_ParticleGun_20261217.root", "NaIEvent")
#     n, index_to_name, name_to_index, rows = trees["NaIEvent"]
#     energy = [row[name_to_index["EnergyDeposit_keV"]] for row in rows]
import ROOT
import numpy as np
import matplotlib.pyplot as plt
import code

# Reads every entry of a TTree.
# Returns (index -> branch name, branch name -> index, rows, number of
# entries), where rows is a list with one list of branch values per entry.
# Returns (None, 0) if tree is None.
def read_tree(tree):
    # Check if the tree is successfully loaded
    if tree:
        # Get the total number of entries in the tree
        numEntries = tree.GetEntries()

        # Get the list of branches in the tree
        branches = tree.GetListOfBranches()

        # Get the total number of branches
        numBranches = len(branches)

        # Create a dictionary to map branch indices to their names
        branchIndex_map = {}
        branchIndx_map = {}
        for i, branch in enumerate(branches):
            branch_name = branch.GetName()
            branchIndex_map[branch_name] = i
            branchIndx_map[i] = branch_name

        # Create an empty NumPy array to store the data
        data_array = []

        # Loop through each event in the tree
        for i, event in enumerate(tree):
            if(i%100000 == 0):
                print(f"Read Entry {i}")
            data_array.append([])
            # Loop through each branch in the tree
            for j in range(numBranches):
                # Get the value of the branch for the current event and store it in the data array
                data_array[i].append(getattr(event, f"{branchIndx_map[j]}"))
        
        return branchIndx_map, branchIndex_map, data_array, numEntries
    else:
        # If the tree is not loaded, return None
        print("Check the Tree name")
        return None, 0


# Reads every TTree in the file fname.
# Returns {tree name: (entries, index -> name, name -> index, rows)}.
# Note: this function is replaced by the two-argument read_file below,
# so it cannot be called once the module is loaded.
def read_file(fname):
    # Open the file to read
    root_file = ROOT.TFile.Open(fname)

    # Get the list of keys
    keys = root_file.GetListOfKeys()

    # Create a dictionary storing the different Tree names and corresponding data
    fTrees = {}

    #check if the key is for TTree object and read the data
    for key in keys:
        # Get the object associated with the key
        obj = root_file.Get(key.GetName())  

        # Check if the object is a TTree
        if isinstance(obj, ROOT.TTree):
            fTree_name = key.GetName()                                                      # Get the TTree name
            branchIndx_map, branchIndex_map, data_array, numEntries = read_tree(obj)        # Read the TTree
            fTrees[fTree_name] = (numEntries, branchIndx_map, branchIndex_map, data_array)  # Store the output in a dictionary

    return fTrees

# Reads only the tree named ftree from the file fname.
# Returns {ftree: (entries, index -> name, name -> index, rows)}, or an
# empty dict if the file has no such tree.
def read_file(fname,ftree):
    # Open the file to read
    root_file = ROOT.TFile.Open(fname)

    # Get the list of keys
    keys = root_file.GetListOfKeys()

    # Create a dictionary storing the different Tree names and corresponding data
    fTree = {}

    #check if the key is for TTree object and read the data
    if(any(key.GetName() == ftree for key in keys)):
        # Get the object associated with the key
        obj = root_file.Get(ftree)  

        # Check if the object is a TTree
        if isinstance(obj, ROOT.TTree):
            branchIndx_map, branchIndex_map, data_array, numEntries = read_tree(obj)        # Read the TTree
            fTree[ftree] = (numEntries, branchIndx_map, branchIndex_map, data_array)  # Store the output in a dictionary

    return fTree
