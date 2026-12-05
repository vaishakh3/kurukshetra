#!/bin/bash
# usage: face_close.sh KRISHNA -> ~/work/fc_<who>.jpg (the face alone, front and three-quarter, large)
cd "$(dirname "$0")/../.." && ~/tools/blender-4.5.17-linux-x64/blender -b --python Tools/blender/face_lab.py -- ~/work/fc_$1 $1 close 2>&1 | grep -E "Error|Traceback|line [0-9]+,"; python3 -c "
from PIL import Image; import os
W=Image.new('RGB',(2200,1100))
for i in range(2): W.paste(Image.open(os.path.expanduser('~/work/fc_$1.c%d.png'%i)).convert('RGB'),(i*1100,0))
W.save(os.path.expanduser('~/work/fc_$1.jpg'),quality=92)"
