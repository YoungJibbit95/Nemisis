"""Canneto. One continuous north bank. Coordinates in metres, +Y up, +Z toward the lake."""
from bisect import bisect_right
from math import cos, sin, tau
from random import Random

from approdo_geometry import Surface, cross, sub, unit

X0 = -124.75
WIDTH = 21.60
X1 = X0+WIDTH
N = 288
# Wet toe, broken gravel ledge, reed shelf, humus and a buried shoulder.
D = (-.68, -.42, -.31, -.205, -.085, .045, .195, .31, .46,
     .63, .82, 1.07, 1.32, 1.64, 2.01, 2.44, 2.84, 3.26, 3.62)
PROFILE = (-.033, -.003, .022, .059, .082, .098, .103, .108, .142,
           .151, .145, .122, .078, .058, .042, .029, .023, .008, -.019)
ANCHOR = (-114.7102, .011, -40.5919)
SCALE = (1, 1, 1)
ANGLE = 0
SPUR_X = -112.58


def spur_mask():
    # Actual footprint between the Scorcio paving and the start of the shingle.
    return SPUR_X, -41.7, 1.02, 1.56, 1., 0.


def smooth(t):
    t = min(1., max(0., t))
    return t*t*(3-2*t)


class Bank:
    def __init__(self, water):
        rim = sorted((x-114., z-29.) for i, (x, _, z) in enumerate(water)
                     if (i%65 in (0,64) or i//65 in (0,64)) and z < -5.8)
        self.x, self.z = zip(*rim)
        if not (self.x[0] < X0-1 and self.x[-1] > X1+1):
            raise ValueError("Check lake grid")

    def edge(self, x):
        i = bisect_right(self.x, x)
        t = (x-self.x[i-1])/(self.x[i]-self.x[i-1])
        return self.z[i-1]*(1-t)+self.z[i]*t

    def point(self, x, j):
        d = D[j]
        shoal = .085*sin(x*2.39)+.052*sin(x*5.7+.3)+.025*sin(x*11.3)
        margin = .12*sin(x*1.1)-.047*sin(4.5*x)
        z = self.edge(x)-d+shoal*(1-smooth((d-.1)/1.6))+margin*min(1,abs(d)*.62)
        # Keep a low recess to the water under the willow and a dry upper trail.
        cut = smooth((abs(x-SPUR_X)-.57)/.49)
        swale = .84+.19*sin(1.7*x+.83*d)+.097*cos(4.18*x-.36*d)
        noise = .006*sin(x*13+d*11)+.004*sin(x*31-d*2.1)+.003*cos(x*9+d*21)
        top = PROFILE[j]
        if 2 <= j <= 14:
            rise = .5+.5*cut
            top = max(top*(.95 if j < 8 else .68),
                      top*swale*rise+noise)
        if d >= .31:
            # A small crown covers the older moss-covered Riva shoulder.
            top = min(top, .0685+.15*cut)
        if d > 1.22:
            top = min(top, .026+(.16*cut+.002)*(1-smooth((d-1.3)/1.46)))
        tail = smooth(min(x-X0,X1-x)/.67)
        y = -.026+(top+.026)*tail
        return x, y, z

    def grid(self):
        return [[self.point(X0+i*WIDTH/N, j) for j in range(len(D))] for i in range(N+1)]


def floor_at(grid, x, d):
    cell = (x-X0)*N/WIDTH
    i = max(0,min(N-1,int(cell)))
    j = max(0,min(len(D)-2,bisect_right(D,d)-1))
    u,v = cell-i, (d-D[j])/(D[j+1]-D[j])
    # Interpolate on the very same diagonal used by the near index stream.
    if u+v <= 1:
        a,b,c = grid[i][j],grid[i+1][j],grid[i][j+1]
    else:
        a,b,c = grid[i+1][j+1],grid[i][j+1],grid[i+1][j]
        u,v = 1-u,1-v
    return tuple(p+(q-p)*u+(r-p)*v for p,q,r in zip(a,b,c))


def ground(m, grid):
    for i,line in enumerate(grid):
        for j,p in enumerate(line):
            dx = sub(grid[min(N,i+1)][j],grid[max(0,i-1)][j])
            dv = sub(line[min(len(D)-1,j+1)],line[max(0,j-1)])
            uv = ((20+i*2008/N)/2048, (16+(D[j]+.68)/4.3*596)/1024)
            m.vertex(p,uv,cross(dx,dv),dx,1)
    for stream,stride,cols in zip(m.levels,(1,2,6),
                                   (range(len(D)),(0,2,3,5,7,8,9,11,12,14,16,18),(0,3,5,8,10,12,15,18))):
        for i in range(0,N,stride):
            a,b = i*len(D),(i+stride)*len(D)
            for s,t in zip(cols,cols[1:]):
                stream.extend(((a+s,b+s,a+t),(a+t,b+s,b+t)))


def spur(m):
    # Crown meets the old path under its southern shoulder. The flared end
    # returns below the new bank under all three detail levels.
    start = len(m.vertices)
    def point(i,j):
        t = i/12-1
        z = -44.86+4.62*j/48
        x = SPUR_X+t*(1.07+.085*cos(z*4)+.04*sin(z*9))+.046*sin(z*3.1)
        top = .0425+.003*sin(x*11+z)*cos(z*2)+.012*smooth((z+42.2)/1.57)
        y = top-.051*t**6-.071*(1-smooth(j/8))-.071*smooth((j-42)/6)
        return x,y,z
    for j in range(49):
        for i in range(25):
            p = point(i,j)
            dx = sub(point(i+1,j),point(i-1,j))
            dz = sub(point(i,j+1),point(i,j-1))
            m.vertex(p,(.343+.274*i/24,.66+.294*j/48),cross(dz,dx),dx,-1)
    for step,stream in zip((1,2,4),m.levels):
        for j in range(0,48,step):
            for i in range(0,24,step):
                a = start+25*j+i
                b = a+25*step
                stream.extend(((a,b,a+step),(a+step,b,b+step)))


def stone(m, rng, pos, size, wet, big, keep):
    x,y,z = pos
    phi = rng.uniform(-.48,.48)
    co,si = cos(phi),sin(phi)
    h = size*rng.uniform(.36,.63)
    depth = size*rng.uniform(.5,.91)
    n = 12 if big else 8
    seed = rng.random()*tau
    phase = rng.random()*tau
    base = len(m.vertices)
    # A common tilt continues across a cluster, with staggered bedding planes.
    ox = rng.uniform(.14,.86)
    oz = rng.uniform(.26,.74)
    def vertex(px,py,pz,nor):
        px,pz = co*px+si*pz,co*pz-si*px
        tx,tz = (px-py*.41)/1.5,(pz-py*.63)/1.5
        uv = ((.024 if wet else .337)+(.5+tx+(ox-.5)*.49)*.281,
              .651+(.5+tz+(oz-.5)*.58)*.315)
        m.vertex((x+px,y+py+.102*px-.048*pz,z+pz),uv,nor,(1.,.102,.017),-1)
    for j,(r,f) in enumerate(((.86,-1.28),(1.,.24),(.77,.78),(.48,.97))):
        for k in range(n):
            angle = tau*k/n+seed
            a,b = cos(angle),-sin(angle)
            irregular = 1+.106*sin(angle*3+phase)+.048*sin(5*angle)
            rx = size*r*(a*irregular+.072*f)
            rz = depth*r*(b*irregular-.095*f)
            ry = h*f*(1+.1*sin(angle*2+phase)+.057*cos(angle*3))
            normal = unit((co*a+si*b,(-.12,.34,1.3,4.)[j],co*b-si*a))
            vertex(rx,ry,rz,normal)
    peak = len(m.vertices)
    vertex(size*.09,h,0.,(-.079,1.,.043))
    for lod,stream in enumerate(m.levels):
        if lod > keep:
            break
        step = 1 if lod==0 else (3 if big and lod==2 else 2)
        rings = (0,1,2,3) if lod==0 and big else ((0,1,2) if lod < 2 else (0,2))
        for k in range(0,n,step):
            a,b = base+k,base+(k+step)%n
            for v,w in zip(rings,rings[1:]):
                stream.extend(((a+v*n,b+v*n,a+w*n),(a+w*n,b+v*n,b+w*n)))
            stream.append((a+rings[-1]*n,b+rings[-1]*n,peak))


def gravel(m, grid):
    rng = Random(606429)
    contacts = []
    for x0,d0 in [(-123.38,.54),(-121.18,-.045),(-119.65,.53),(-117.74,.22),
                  (-115.58,.64),(-114.14,-.045),(-111.12,.15),(-109.47,.54),
                  (-107.94,-.155),(-106.28,.63),(-104.55,.29)]:
        for i in range(4):
            x = x0+(.375*i-.48)+rng.uniform(-.083,.076)
            d = d0+rng.uniform(-.142,.157)
            size = rng.uniform(.19,.317) if i<3 else rng.uniform(.11,.164)
            stone(m,rng,floor_at(grid,x,d),size,d<.38,True,2)
            contacts.append((x,d,size))
    for i in range(182):
        x = rng.uniform(X0+.68,X1-.68)
        d = rng.uniform(-.24,.97)
        if abs(x-SPUR_X) < .8:
            continue
        size = rng.uniform(.025,.079)
        stone(m,rng,floor_at(grid,x,d),size,d<.28,False,int(size>.061))
        contacts.append((x,d,size))
    return contacts


def blade(m, base, angle, reach, height, width, tint, keep, bend):
    a,b = cos(angle),sin(angle)
    tangent = (-b,0,a)
    i = len(m.vertices)
    for j,t in enumerate((0,.365,.711,1)):
        dx = reach*t*(.24+.76*t)
        rise = height*t*(1+bend*(1-t))
        center = (base[0]+a*dx,base[1]+rise,base[2]+b*dx)
        direction = (a*reach*(.24+1.52*t),height*(1+bend*(1-2*t)),b*reach*(.24+1.52*t))
        for side in ((-1,1) if j<3 else (0,)):
            span = side*width*(.72,1.,.74,0)[j]
            uv = (.65+(tint+.5+side*.406)*.055,.964-.302*t)
            m.vertex((center[0]-span*b,center[1],center[2]+span*a),uv,
                     cross(tangent,direction),tangent,-1)
    for lod in range(keep+1):
        stream = m.levels[lod]
        steps = (0,2,4) if lod==0 else ((0,4) if lod==1 else (0,))
        for s,t in zip(steps,steps[1:]):
            stream.extend(((i+s,i+s+1,i+t),(i+t,i+s+1,i+t+1)))
        stream.append((i+steps[-1],i+steps[-1]+1,i+6))


def sedges(m,grid):
    rng = Random(855211)
    for i in range(108):
        x = X0+.63+(WIDTH-1.26)*((i+.5)/108)+rng.uniform(-.095,.095)
        rush = i%4==0
        d = rng.uniform(.03,.61) if rush else rng.uniform(.88,2.14)
        if abs(x-SPUR_X) < 1.05 or (d>1.3 and abs(x+116.01)<.4):
            continue
        scale = (.79+.28*sin(x*2.12)+.14*sin(x*6))*rng.uniform(.89,1.11)
        for k in range(31):
            angle = k*2.4+rng.random()*.43
            r = (.024+.134*(k/30)**.73)*scale
            p = floor_at(grid,x+cos(angle)*r,d+sin(angle)*r)
            root = (p[0],p[1]-.041,p[2])
            h = (.72 if rush else .45)*scale*rng.uniform(.77,1.18)*(1-.54*k/31)
            reach = (.102+.39*k/31)*scale*rng.uniform(.76,1.16)
            tint = rng.choice((0,0,1,1,2) if rush else (1,2,2,3,4,0))
            blade(m,root,angle,reach,h,rng.uniform(.009,.021),tint,
                  2 if k%4==0 else int(k%2==1),rng.uniform(.23,1.08)+.71*k/31)
        if not rush and i%3==1:
            for j in range(5):
                p = floor_at(grid,x+.04*j,d+.068*cos(j))
                blade(m,(p[0],p[1]-.037,p[2]),j*1.66,.092,.52*scale,
                      .008,5,int(j%2==0),.32)


def mesh(water):
    m = Surface()
    grid = Bank(water).grid()
    partitions = []
    for part in (ground,spur,gravel,sedges):
        if part is spur:
            part(m)
        elif part is gravel:
            contacts = part(m,grid)
        else:
            part(m,grid)
        partitions.append([len(m.vertices),*[len(s) for s in m.levels]])
    # Axis-aligned bounds keep the bank outside the view from the market.
    m.vertices = [(sub(p,ANCHOR),n,uv,t) for p,n,uv,t in m.vertices]
    return m, partitions, contacts
