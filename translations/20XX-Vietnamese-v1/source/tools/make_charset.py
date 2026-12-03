import sys, os
sys.path.insert(0, os.path.dirname(__file__))
from genfont import vi_letters
D = r'E:\EpicGames\TwentyXX\data'
out = sys.argv[1]
os.makedirs(out, exist_ok=True)
add = vi_letters()
# charset_default.bnf: single line, append missing letters at the end
t = open(os.path.join(D, 'charset_default.bnf'), 'rb').read().decode('utf-8')
new = ''.join(c for c in add if c not in t)
open(os.path.join(out, 'charset_default.bnf'), 'wb').write((t + new).encode('utf-8'))
print('charset_default.bnf +', len(new))
# extra_chars.bin: first line is the list, then CRLF and an ideographic space; insert before the CRLF
t = open(os.path.join(D, 'extra_chars.bin'), 'rb').read().decode('utf-8')
i = t.index('\r\n')
new2 = ''.join(c for c in add if c not in t)
open(os.path.join(out, 'extra_chars.bin'), 'wb').write((t[:i] + new2 + t[i:]).encode('utf-8'))
print('extra_chars.bin +', len(new2))
