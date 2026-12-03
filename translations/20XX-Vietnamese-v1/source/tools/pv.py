import sys
sys.path.insert(0, r'E:\002.Github\043.ReverseEngine\twentyxx-vi\tools')
from preview import render
from PIL import Image
base, outp, scale = sys.argv[1], sys.argv[2], int(sys.argv[3])
lines = [
    'Tiếng Việt ạ ả ấ ầ ẩ ẫ ậ ơ ư đ',
    'ẮẰẲẴẶ ỚỜỞỠỢ ỨỪỬỮỰ ĐĨŨỈỊỌỎ',
    'ắằẳẵặ ớờởỡợ ứừửữự ĩũỉị ỳỵỷỹ',
    'ếềểễệ ốồổỗộ ẤẦẨẪẬ ẾỀỂỄỆ ỐỒỔỖỘ',
    'Chọn ngôn ngữ: Tiếng Việt',
]
ims = [render(base, t, scale) for t in lines]
W = max(i.width for i in ims); H = sum(i.height for i in ims)
o = Image.new('L', (W, H), 40); y = 0
for i in ims:
    o.paste(i, (0, y)); y += i.height
o.save(outp)
