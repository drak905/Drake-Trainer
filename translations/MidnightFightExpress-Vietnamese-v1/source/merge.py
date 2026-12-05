import json,glob,os,sys
sys.path.insert(0,".")
from make_chunks import esc, unesc
from check_chunk import read_tsv
d=json.load(open(r"../_scratch/text/English.txt",encoding="utf-8-sig"))
vn={"English":"Tiếng Anh","French":"Tiếng Pháp","German":"Tiếng Đức","Japanese":"Tiếng Nhật","Chinese":"Tiếng Trung giản thể","Spanish":"Tiếng Tây Ban Nha","Polish":"Tiếng Ba Lan","Russian":"Tiếng Nga","BrazilianPortuguese":"Tiếng Bồ Đào Nha (Brazil)"}
tr={}
for p in sorted(glob.glob("chunks/out_*.tsv")):
    rows,bad=read_tsv(p); assert not bad,(p,bad); tr.update(rows)
n_vi=n_en=0
os.makedirs("data",exist_ok=True)
with open("data/strings_vi.tsv","w",encoding="utf-8",newline="\n") as f:
    for k,v in d.items():
        if k.startswith("Languages."): t=esc(vn[k.split(".",1)[1]])
        elif k in tr: t=tr[k]; n_vi+=1
        else: t=esc(v); n_en+=1   # empty values and (until finished) untranslated keys fall back to English
        f.write(k+"\t"+t+"\n")
    f.write("Languages.Vietnamese\tTiếng Việt\n")
print("translated",n_vi,"english fallback",n_en,"total",len(d))
