"""One shore atlas. Bake two pinned CC0 ground scans at world scale with a wet line and shingle."""
import io
import numpy as np
from PIL import Image

from canneto_geometry import WIDTH, X0


def atlas(scans, grid, contacts):
    rng = np.random.default_rng(550601)
    images = [np.zeros((1024,2048,3), dtype=np.uint8) for _ in range(3)]

    def sample(k,channel,u,v):
        doc,views = scans[k]
        blob = views[doc['images'][channel]['bufferView']]
        image = np.asarray(Image.open(io.BytesIO(blob)).convert('RGB'))
        h,w = image.shape[:2]
        return image[(v*h).astype(np.int32)%h,(u*w).astype(np.int32)%w].astype('f')

    def texture(section, color, height, roughness, ao, detail=None):
        gy,gx = np.gradient(height)
        slope = np.stack([-gx,-gy,np.ones_like(gx)],axis=-1)
        if detail is not None:
            slope[:,:,:2] += (detail[:,:,:2]-128)*.003
        slope /= np.linalg.norm(slope,axis=-1,keepdims=True)
        images[0][section] = np.clip(color,0,255)
        images[1][section] = np.clip(np.stack(np.broadcast_arrays(ao,roughness,0),-1),0,255)
        images[2][section] = np.clip(128+slope*127,0,255)

    def smooth(a):
        s = np.clip(a,0,1)
        return s*s*(3-2*s)

    def noise(w,h):
        pixels = Image.fromarray(rng.normal(size=(h,w)).astype('f'))
        return np.asarray(pixels.resize((x.shape[1],x.shape[0]),Image.Resampling.BICUBIC))

    # The first 2008 texels along X cover 21.60 m. Recover the actual lake
    # curve from the cooked vertices so stones retain scale through the bends.
    y,x = np.indices((636,2048),dtype='f')+.5
    x = (x-20)*WIDTH/2008
    d = (y-16)*4.3/596-.68
    rim = np.array([line[5] for line in grid])
    z = np.interp(x+X0,rim[:,0],rim[:,2]).astype('f')+39-d
    cloudy = noise(13,4)
    patch = noise(55,14)
    sand = noise(762,193)
    grit = noise(2048,636)
    t = x*.41+z*.073+patch*.021
    q = -z*.41+x*.073+cloudy*.024
    rock = sample(0,0,t,q)
    silt = sample(1,0,(x+z*.29)*.33,(-z+x*.29)*.33)
    # Desaturate the green moss in the scan toward silty limestone, retaining
    # small dark pits. Copper leaf litter takes over on the drier shoulder.
    fleck = rock[:,:,0]-rock[:,:,1]
    lum = .59*rock[:,:,0]+.41*rock[:,:,1]+.21*fleck
    bluff = (lum*1.27+29)[...,None]*[1.09,1.015,.889]
    wet = 1-smooth((d-.08+.095*patch+.043*cloudy+.021*sand)/.61)
    algae = 1-smooth((d+.074+.089*patch)/.32)
    soil = smooth((d-.69+.39*cloudy+.16*patch+.046*sand)/1.15)
    litter = silt*[.89,.83,.68]
    base = bluff+(litter-bluff)*soil[...,None]
    base *= 1-wet[...,None]*np.array([.395,.35,.29])
    base += algae[...,None]*[-13,2,-1]

    # Gravel grains from jittered cells, varying radius and bedding direction.
    a,b = (x+z*.37)*12.2,(-z+x*.37)*15.9
    i,j = np.floor(a).astype('i'), np.floor(b).astype('i')
    spots = rng.uniform(.05,.95,(128,512,4)).astype('f')
    dist = np.full_like(x,10.)
    value = np.zeros_like(x)
    for dx in (-1,0,1):
        for dy in (-1,0,1):
            seed = spots[(j+dy)%128,(i+dx)%512]
            u,v = a-i-dx-seed[:,:,0],b-j-dy-seed[:,:,1]
            r = (u*u+v*v)/(.023+.24*seed[:,:,2])
            value = np.where(r < dist, seed[:,:,3],value)
            dist = np.minimum(dist,r)
    on = (1-soil)*smooth(.81+.43*patch+.41*cloudy)
    pebble = on*smooth(1.38-dist)
    shade = base+(grit*6+5*cloudy+4*patch+sand*5)[...,None]
    shade += (on*(value-.51)*64*pebble + 12*pebble -
              on*26*np.exp(-4*(dist-1)**2))[...,None]
    relief = .08*grit+.146*sand+1.03*pebble+(silt[:,:,0]-125)*soil*.007
    normal = sample(0,2,t,q)
    normal += (sample(1,2,(x+z*.29)*.33,(-z+x*.29)*.33)-normal)*soil[...,None]
    cavity = 232-38*np.exp(-5*(dist-1)**2)*on+4*patch-6*soil
    for px,pd,radius in contacts:
        col = round((px-X0)*2008/WIDTH+20)
        row = round((pd+.68)*596/4.3+16)
        n = round(radius*231)+1
        square = np.s_[max(0,row-n):row+n,max(0,col-n):col+n]
        r2 = ((x[square]+X0-px)/radius)**2 + ((d[square]-pd)/(.83*radius))**2
        weight = smooth(1.35-.69*r2)
        shade[square] *= (1-.32*weight)[...,None]
        cavity[square] *= 1-.61*weight
    rough = 207-113*wet+9*grit+13*cloudy+13*soil
    texture(np.s_[:636,:],shade,relief,rough,cavity,normal)

    for ix in range(2):
        y,x = np.indices((388,652),dtype='f')
        x /= 652
        y /= 388
        scan = sample(0,0,x*.77,y*.77)
        detail = sample(0,2,x*.77,y*.77)
        grain = noise(450,219)
        crust = noise(32,19)
        line = noise(6,43)
        vein = np.exp(-abs(4*np.sin(y*17+x*2+.67*noise(4,7)+.09*line))**2)
        height = .13*grain+.15*crust+.25*line-.46*vein
        amount = .94*scan[:,:,0]+4*grain+6*crust+5*line+noise(4,4)*10+34*vein
        tone = ([27,31,34]+amount[...,None]*[.74,.72,.69] if ix==0 else
                [53,52,48]+amount[...,None]*[1.02,.92,.79])
        if ix:
            dust = smooth(.73+noise(24,18)*.16)
            tone += (dust*19+noise(180,319)*7)[...,None]
        texture(np.s_[636:,ix*652:(ix+1)*652],tone,height,
                (98 if ix==0 else 178)+9*crust+11*grain,235+6*crust,detail)

    palette = [(62,94,50),(88,114,53),(120,136,68),(150,149,79),(163,128,64),(195,167,94)]
    for i,base in enumerate(palette):
        lo,hi = round(2048*(.65+i*.055)),round(2048*(.65+(i+1)*.055))
        y,x = np.indices((388,hi-lo),dtype='f')
        x /= hi-lo
        y /= 388
        fibre = noise(50,5)
        stem = np.exp(-((x-.5)*32)**2)
        edge = np.abs(x-.5)
        stain = noise(12,21)
        color = base+(stem*21+edge*27+fibre*6+stain*3)[...,None]
        color += smooth((.33-y+.038*stain)*3)[...,None]*[61,36,7]
        texture(np.s_[636:,lo:hi],color*(1-.63*y[...,None]**2),
                stem*1.53+fibre*.12,168+12*fibre,248-72*y*y)
    for arr in images:
        arr[636:,1304:1331] = arr[636:,1303:1304]
        arr[636:,hi:] = arr[636:,hi-1:hi]
    packed = []
    for i,(arr,size) in enumerate(zip(images,[(2048,1024),(512,256),(1024,512)])):
        image = Image.fromarray(arr).resize(size,Image.Resampling.LANCZOS)
        buf = io.BytesIO()
        image.save(buf,"PNG" if i else "JPEG",quality=95,subsampling=0)
        packed.append(buf.getvalue())
    return packed
