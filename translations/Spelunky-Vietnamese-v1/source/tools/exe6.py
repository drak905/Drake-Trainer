import pickle, sys
ins = pickle.load(open(r'E:\002.Github\043.ReverseEngine\artifacts\spelunky\vi\work\ins.pkl', 'rb'))
keys = sys.argv[1:]
for i, (a, m, o, s) in enumerate(ins):
    if any(k in o for k in keys):
        print(hex(a), m, o)
