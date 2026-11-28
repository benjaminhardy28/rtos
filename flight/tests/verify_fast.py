import ctypes as C
from pathlib import Path
import csv,sys,math
lib=C.CDLL(str(Path(sys.argv[1]).resolve()))
def arr(xs):return (C.c_float*len(xs))(*xs)
peak=0
for line in csv.reader((Path(__file__).parent/'fast_reference.csv').open()):
    rate,k,*v=map(float,line)
    if k==0:i=f=arr([0,0])
    d,ii,ff=arr([0]*4),arr([0,0]),arr([0,0])
    lib.run_rate_kernel(arr(v[:4]),arr(v[4:7]),C.c_float(v[7]),i,f,d,ii,ff)
    for j,(x,y) in enumerate(zip([*d,*ii,*ff],v[8:])):
        e=abs(x-y)
        assert math.isfinite(e) and e<=(1e-4 if j<4 else 1e-8)+1e-6*abs(y),(rate,k,j,x,y)
        if j<4:peak=max(peak,e)
    i,f=ii,ff
print('PASS MATLAB vs C at 2 and 4 kHz including doubled dt; max motor error',peak)
