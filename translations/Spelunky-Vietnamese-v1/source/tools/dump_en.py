import sys
from pct import *
recs, _, _ = parse(open(rf'{LOC}\strings.pct', 'rb').read(), 'latin-1')
with open(r'E:\002.Github\043.ReverseEngine\artifacts\spelunky\vi\work\en.tsv', 'w', encoding='utf-8', newline='\n') as f:
    for i, r in enumerate(recs):
        f.write(f"{i}\t{r['key']}\t{r['text']}\n")
print(len(recs))
