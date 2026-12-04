#!/bin/bash
# usage: face_lab.sh ARJUNA|KRISHNA  -> ~/work/fl_<who>.jpg (front, three-quarter, profile)
cd "$(dirname "$0")/../.." && ~/tools/blender-4.5.17-linux-x64/blender -b --python Tools/blender/face_lab.py -- ~/work/fl_$1 $1 2>&1 | grep -E "Error|Traceback|line [0-9]+,"; python3 -c "
from PIL import Image; import os
W=Image.new('RGB',(1920,760))
for i in range(3): W.paste(Image.open(os.path.expanduser('~/work/fl_$1.%d.png'%i)).convert('RGB'),(i*640,0))
W.save(os.path.expanduser('~/work/fl_$1.jpg'),quality=90)"
