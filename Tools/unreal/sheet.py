# Contact sheet of 12 frames between two indices:  python3 Tools/unreal/sheet.py 5 210 /tmp/out.png
import sys,glob
from PIL import Image
fs=sorted(glob.glob('/tmp/ueshots/ue_*.png')); a,b,n=int(sys.argv[1]),int(sys.argv[2]),12
b=min(b,len(fs)-1); idx=[a+(b-a)*i//n for i in range(n)]
o=Image.new('RGB',(2400,1012))
for i,k in enumerate(idx): o.paste(Image.open(fs[k]).convert('RGB').resize((600,337)),((i%4)*600,(i//4)*337))
o.save(sys.argv[3]); print(len(fs),idx)
