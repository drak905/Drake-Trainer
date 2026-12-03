import re,sys
l=open(r'E:\002.Github\043.ReverseEngine\artifacts\twentyxx\_scratch\exe_strings.txt',encoding='utf-8',errors='replace').read().split('\n')
pat=re.compile(sys.argv[1])
n=0
for i,s in enumerate(l):
    if pat.search(s):
        print('---',i)
        for j in range(max(0,i-int(sys.argv[2])),min(len(l),i+int(sys.argv[2])+1)):
            print(j,l[j][:150])
        n+=1
        if n>int(sys.argv[3]): break
