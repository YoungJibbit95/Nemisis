"""Modular façades on existing Arcade and Insula masonry. Metres, Y up, +Z front."""
from math import cos, sin, radians
from approdo_geometry import Surface, cross, sub


class Facade(Surface):
    def __init__(self):
        super().__init__()
        self.turn(0, 0)

    def turn(self, yaw, depth):
        self.depth = depth
        self.s = round(sin(radians(yaw)))
        self.c = round(cos(radians(yaw)))

    def point(self, x, y, d):
        z = d+self.depth
        return (self.c*x+self.s*z, y, self.c*z-self.s*x)

    def quad(self, tile, p, q, r, s, tiers=3):
        points = [self.point(*v) for v in (p, q, r, s)]
        tangent = sub(points[1], points[0])
        normal = cross(tangent, sub(points[3], points[0]))
        i = len(self.vertices)
        for k, v in enumerate(points):
            u = .972 if k in (1, 2) else .028
            t = .972 if k < 2 else .028
            self.vertex(v, ((tile % 4+u)/4, (tile//4+t)/4), normal, tangent, -1)
        for stream in self.levels[:tiers]:
            stream.extend(((i, i+1, i+2), (i, i+2, i+3)))

    def face(self, tile, a, b, y, h, z, tiers=3):
        self.quad(tile, (a,y,z), (b,y,z), (b,h,z), (a,h,z), tiers)

    def trim(self, tile, a, b, y, h, back, z, tiers=2):
        self.face(tile, a,b,y,h,z,tiers)
        self.quad(tile, (a,y,back), (a,y,z), (a,h,z), (a,h,back), tiers)
        self.quad(tile, (b,y,z), (b,y,back), (b,h,back), (b,h,z), tiers)
        self.quad(tile, (a,h,z), (b,h,z), (b,h,back), (a,h,back), tiers)
        self.quad(tile, (a,y,back), (b,y,back), (b,y,z), (a,y,z), tiers)

    def window(self, x, y, style, radius=.74, simple=False):
        a,b = x-radius,x+radius
        lo,hi = y-.9,y+.9
        # The inset glass and its four returns survive every switch.
        self.face(9+style%3, a,b,lo,hi,.014)
        if simple:
            for sign,edge in ((-1,a),(1,b)):
                outer=edge+sign*.114
                l,r = sorted(((edge,.014),(outer,.147)))
                self.quad(4, (l[0],lo,l[1]), (r[0],lo,r[1]), (r[0],hi,r[1]), (l[0],hi,l[1]), 2)
                u,v=sorted((outer,outer+sign*.46))
                self.face(6+style%3,u,v,lo,hi,.151)
            self.trim(3,a-.18,b+.18,lo-.105,lo,-.006,.214,2)
            self.trim(3,a-.15,b+.15,hi,hi+.119,-.006,.174,1)
            return
        self.quad(4, (a,lo,.117), (a,lo,.014), (a,hi,.014), (a,hi,.117))
        self.quad(4, (b,lo,.014), (b,lo,.117), (b,hi,.117), (b,hi,.014))
        self.quad(3, (a,lo,.117), (b,lo,.117), (b,lo,.014), (a,lo,.014))
        self.quad(4, (a,hi,.014), (b,hi,.014), (b,hi,.117), (a,hi,.117))
        for sign,edge in ((-1,a),(1,b)):
            u,v = sorted([edge, edge+sign*.118])
            self.trim(3,u,v,lo,hi,.117,.157,1)
            self.levels[1].extend(self.levels[0][-10:-8])
            self.levels[2].extend(self.levels[0][-10:-8])
            # Hinges at the outside jamb, alternating open angles.
            hinge = edge+sign*.136
            opened = (style+sign)%5
            width = .56 - opened*.031
            end = hinge+sign*width
            z = .194+(.045 if y<3 else .187)*opened/4
            x0,x1 = (end,hinge) if sign<0 else (hinge,end)
            z0,z1 = (z,.171) if sign<0 else (.171,z)
            self.quad(6+style%3, (x0,lo+.04,z0), (x1,lo+.04,z1),
                      (x1,hi-.04,z1), (x0,hi-.04,z0))
            if opened:
                self.quad(5, (x1,lo+.04,z1-.035), (x0,lo+.04,z0-.035),
                          (x0,hi-.04,z0-.035), (x1,hi-.04,z1-.035), 2)
                z0,z1=(z,z-.035) if sign>0 else (z-.035,z)
                self.quad(6+style%3, (end,lo+.04,z0), (end,lo+.04,z1),
                          (end,hi-.04,z1), (end,hi-.04,z0), 2)
                for k in (.24,1.56):
                    self.trim(13, hinge-.051,hinge+.051,lo+k,lo+k+.038,.154,.208,1)
        self.trim(3,a-.18,b+.18,lo-.105,lo,.012,.246,3)
        self.trim(3,a-.15,b+.15,hi,hi+.119,.018,.201,2)
        self.levels[2].extend(self.levels[1][-10:-8])
        self.trim(5,x-.027,x+.027,lo,hi,.014,.068,1)
        self.trim(3,a-.19,b+.19,hi+.119,hi+.16,.1,.237,1)
        for k in (-.30,.30):
            self.trim(5,a,b,y+k-.019,y+k+.019,.015,.05,1)
        self.trim(3,x-.113,x+.113,hi-.04,hi+.213,.177,.263,2)

    def balcony(self, x, floor):
        # Existing Juliet deck, posts and handrail are physical placement references.
        for s in (-1,1):
            u=x+s*1.225
            self.trim(4,u-.095,u+.095,floor-.31,floor-.181,.116,1.14,2)
            self.trim(3,u-.079,u+.079,floor-.46,floor-.31,.116,.71,2)
            self.trim(13,u-.029,u+.029,floor+.775,floor+.826,.118,1.454,2)
            for i in range(5):
                d=.32+.222*i
                self.trim(13,u-.017,u+.017,floor,floor+.79,d,d+.03,1)
        self.trim(13,x-1.25,x+1.25,floor+.076,floor+.111,1.461,1.494,2)
        for j in range(-5,6):
            u=x+.214*j
            self.trim(13,u-.016,u+.016,floor+.098,floor+.787,1.469,1.501,2)
            if j%2==0:
                self.quad(12,(u,floor+.282,1.508),(u+.085,floor+.441,1.508),
                          (u,floor+.600,1.508),(u-.085,floor+.441,1.508),1)

    def wall(self, half, height, rows, tone, opening=False, arcade=False):
        # Split the plaster around every aperture. No hidden wall across the door.
        y0 = .01
        for floor,(y,centers) in enumerate(rows):
            lo,hi = y-.9,y+.9
            start = -half
            for n,x in enumerate(centers):
                if opening and not floor and start < -2 and x > 2:
                    self.face(tone,start,-2,y0,hi,.117)
                    start = 2
                r = .85 if arcade else .74
                self.face(tone,start,x-r,y0,hi,.117)
                self.face(tone,x-r,x+r,y0,lo,.117)
                start = x+r
                self.window(x,y, n+floor+tone*2,r)
            self.face(tone,start,half,y0,hi,.117)
            if not floor and opening:
                self.face(tone,-2,2,2.7,hi,.117)
                for sign in (-1,1):
                    a,b = sorted((2*sign,2.24*sign))
                    self.trim(3,a,b,.012,2.85,.012,.241,3)
                    self.trim(4,a-.055,b+.055,.02,.395,.116,.271,2)
                    self.trim(3,a-.07,b+.07,2.51,2.69,.122,.29,2)
                self.trim(3,-2.36,2.36,2.72,2.88,.04,.247,3)
                self.trim(5,-1.81,1.81,3.11,3.77,.106,.165,3)
                for k in range(6):
                    self.face(10,-1.77+.59*k,-1.19+.59*k,3.15,3.73,.167,2)
                for k in range(8):
                    self.face(12,-2+.50*k,-1.50+.50*k,2.737,2.86,.249,2)
            y0=hi
        self.face(tone,-half,half,y0,height,.117)
        for a,b in ([(-half,-2.24),(2.24,half)] if opening else [(-half,half)]):
            k=a
            while k<b-.001:
                t=min(k+2.25,b)
                self.face(14,k,t,.009,.83,.143)
                k=t
            self.trim(4,a,b,.83,.906,.02,.19,2)
        self.trim(3,-half,half,height-.342,height-.194,.1,.182,3)
        self.trim(4,-half,half,height-.193,height-.028,.098,.276,3)
        for y in ([4.094,7.51] if arcade else [4.215,7.273]):
            self.trim(3,-half,half,y-.081,y+.07,.113,.156,2)
        k=-half
        while k<half-.001:
            t=min(k+1.15,half)
            band = 7.16 if arcade else height-.652
            self.face(12,k,t,band,band+.258,.124)
            if not arcade or abs(k)>1:
                self.trim(3,k+.03,k+.139,height-.326,height-.089,.117,.233,1)
            k=t
        for sign in (-1,1):
            self.trim(3,*sorted((sign*(half-.24),sign*(half+.118))),.01,height-.03,-.008,.144,3)
            for i in range(int(height/.53)):
                a,b=sorted((sign*(half-.31-.12*(i%2)),sign*(half-.006)))
                self.face(3 if i%4 else 4,a,b,i*.53+.02,i*.53+.526,.17,2)


def geranium(model):
    """Half-scale at the existing right-hand edge of each Juliet balcony."""
    from math import tau
    from fiera_geometry import Craft

    m = Craft()
    ivory = model == "avorio"
    # Local +Z points toward the side rail. Keep the vessel within 20 cm
    # of its centre, and train the branches toward the centre of the deck.
    for tile, rings in (
        (4, ((0,.215),(.047,.225),(.105,.248),(.35,.312),(.414,.315))),
        (6, ((.356,.314),(.365,.335),(.418,.335),(.431,.306),(.392,.284))),
        (5, ((.393,.285),(.394,.006))),
        (0 if ivory else 1, ((.276,.296),(.312,.306))),
    ):
        def place(u, v):
            height, radius = rings[round(v*(len(rings)-1))]
            return radius*cos(tau*u), height, -radius*sin(tau*u)
        # A coarse strip directly across the rolled lip would face inward.
        m.patch(tile,16,len(rings)-1,place,repeat=True,levels=2 if tile==6 else 3)
    for i in range(10):
        a = i*2.399 + (1.71 if ivory else .36)
        size = .19+.034*i
        x,z = size*cos(a),size*sin(a)-.19
        height = (1.35-.056*i if i<6 else 1.24-.094*i) + .063*sin(5*a)
        root = (.14*cos(a),.391,.14*sin(a))
        end = (x,height,z)
        m.cord(15,root,end,.016)
        for j in range(6):
            t = .16+j*.145
            start = tuple(v+(w-v)*t for v,w in zip(root,end))
            yaw = a+j*2.4
            span = .325-.017*j
            m.leaf(start,(span*cos(yaw),.103-.025*j,span*sin(yaw)-.065),
                   .208-.012*j,15 if (i+j)%3==1 else 10,levels=3 if j%2==0 else 2)
        if i<6:
            petal = 11 if ivory and i%3 else 8
            m.fruit(petal,end,(.109,.089,.111),levels=3)
            for j in range(5):
                b = a+tau*j/5
                spot = (x+.091*cos(b),height+.027*sin(3*b),z+.091*sin(b))
                m.fruit(petal,spot,(.064,.074,.064),levels=1)
    return m


def build(model):
    m=Facade()
    if model in ("stampa","ottica"):
        tone = 0 if model=="stampa" else 1
        for front in (True,False):
            m.turn(0 if front else 180,8.22)
            sign=1 if front else -1
            rows=[(y, sorted(x*sign for x in centers)) for y,centers in
                  [(2,(-6,4)),(5.4,(-6,-1,4)),(8.8,(-6,-1,4))]]
            m.wall(9.22,10.2,rows,tone,True,True)
            if front:
                for x in (-6,-1,4):
                    for y in (4.5,7.9):
                        m.balcony(x,y)
        for yaw in (-90,90):
            m.turn(yaw,9.22)
            m.wall(8.22,10.2,[(2,(-5,0,5)),(5.4,(-5,0,5)),(8.8,(-5,0,5))],tone,False,True)
    elif model=="fondaco":
        for yaw,depth,half,xs in [(0,6.5,4.5,(-2.5,1.5)), (180,6.5,4.5,(-1.5,2.5)),
                                  (-90,4.5,6.5,(-4,0,4)),(90,4.5,6.5,(-4,0,4))]:
            m.turn(yaw,depth)
            m.wall(half,11,[(y,xs) for y in (2.905,5.905,8.905)],2)
    else:
        outer = model=="perimetro"
        count=3 if outer else int(model[-1])
        for i in range(count):
            m.window(0,(2+3.4*i if outer else 2.905+3*i),i+(2 if outer else count),
                     .85 if outer else .74,True)
    return m
