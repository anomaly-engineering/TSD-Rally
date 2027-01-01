# Who stands there: their build, their clothes and what they are doing. Everybody is made up.
from person import *

POCKETS = dict(hands=[(.180, -.475, -.105)] * 2, elbows=[(.9, -.2, 1)] * 2, grip=(None, None), sit=(1, 1))
BULGE = [((-.135, .0, -.110), .050), ((.135, .0, -.110), .050)]
FOLDED = dict(hands=[(-.070, -.245, -.225), (-.060, -.300, -.170)], elbows=[(.75, -1, .15)] * 2, grip=('tuck', 'tuck'), fingers=[(-1, .12, .35), (-1, .20, .20)], palm=[(0, .15, 1), (0, .15, 1)], round=True)
# weight on one leg: the hip goes out to that side, the shoulders tip back over it
LEFT = dict(hip=(-.030, None, 0), pelvis=(.05, 0, -.06), chest=(.04, .02, .035), feet=[(.095, .03, .20, 0), (.15, -.09, .38, 0)])
RIGHT = dict(hip=(.030, None, 0), pelvis=(-.06, 0, .06), chest=(-.04, .02, -.035), feet=[(.15, -.08, .38, 0), (.095, .04, .20, 0)])
WIDE = dict(hip=(0, None, 0), pelvis=(0, 0, 0), chest=(0, .0, 0), feet=[(.17, -.02, .30, 0), (.17, .02, .34, 0)])
SEAT = dict(hip=(0, .475, .02), pelvis=(0, -.16, 0), chest=(0, .02, 0), feet=[(.15, -.44, .22, 0), (.12, -.40, .15, 0)], knees=[(.35, 1, -.6)] * 2)

FAIR, ROSY, OLIVE, BROWN, DEEP, LIGHT = (.50, .30, .21), (.52, .28, .20), (.38, .22, .14), (.20, .098, .055), (.085, .038, .021), (.50, .33, .23)
BLACK, DARKB, CHEST, SAND, GREYH, WHITEH, RED = (.010, .009, .009), (.040, .024, .015), (.085, .042, .020), (.22, .14, .070), (.26, .255, .25), (.46, .45, .44), (.20, .065, .022)


def col(*c):
    return np.array(c, float)


def Tom():
    P = Person(tall=1.80, face=Face(jaw=.4, age=.4, stubble=.5, skin=FAIR, hair=DARKB), pose=dict(RIGHT, **POCKETS, head=(.10, .02, .03)))
    P.top('rain', bulge=BULGE)
    P.trousers('jeans')
    P.shoes()
    P.hands()
    P.heads(lambda m, F, put: hair(m, F, put, 'short', DARKB, thick=.014))
    return P, dict(kind=0)


def Ann():      # arms folded, beanie over long hair
    P = Person(tall=1.68, woman=1., seed=2, face=Face(woman=1, age=.15, lips=.4, skin=ROSY, hair=CHEST), pose=dict(LEFT, **FOLDED, head=(-.12, .02, -.05)), inner=(.11, .10, .09), hood=False)
    P.top('puff', sleeve=.026, cuffr=.040, length=-.07, hem=.026, pockets=True)
    P.trousers('tights', fit=.006, kneefit=.008, hemr=.052, grow=.03, end=.085)
    P.shoes(col=(.10, .055, .03))
    P.hands()

    def top(m, F, put):
        u = beanie(m, F, put, pom=True)
        hair(m, F, put, 'long', CHEST, thick=.007, under=u)
    P.heads(top)
    return P, dict(kind=0)


def Gus():      # big man with a beard, hands on his hips
    P = Person(tall=1.76, wide=1.06, stout=1.20, belly=.075, seed=3, face=Face(jaw=.6, full=.8, age=.95, nose=.6, nosew=.4, skin=ROSY, hair=GREYH), collar='stand', open=.8, inner=(.20, .19, .17),
               pose=dict(WIDE, hands=[(.215, -.425, .015)] * 2, elbows=[(1, -.1, .55)] * 2, grip=('tuck', 'tuck'), fingers=[(-.25, -.62, -.75)] * 2, palm=[(-1, 0, .1)] * 2, sit=(1, 1), head=(.05, -.03, 0)))
    P.top('fleece', trim='yoke', sleeve=.022, length=-.06, hem=.022, waist=.96)
    P.trousers('cargo', fit=.020, hemr=.080)
    P.shoes(col=(.05, .045, .038), cap_=(.02, .02, .02))
    P.hands()

    def top(m, F, put):
        u = cap(m, F, put)
        hair(m, F, put, 'crop', GREYH, under=u)
        beard(m, F, put, WHITEH, thick=.013)
    P.heads(top)
    return P, dict(kind=0)


def Eva():      # films with her phone
    P = Person(tall=1.71, woman=.95, stout=1.06, seed=4, face=Face(woman=.9, age=.5, full=.3, skin=FAIR, hair=SAND),
               pose=dict(LEFT, hands=[(.112, .050, -.335), (.112, .050, -.335)], elbows=[(.8, -1, -.1)] * 2, grip=('phone', 'phone'), fingers=[(-.38, .90, -.12)] * 2, palm=[(-.75, -.2, -.55)] * 2, round=True, head=(0, .02, 0)))
    P.top('rain', trim='sides', length=-.16, hem=.030, sleeve=.017)
    P.trousers('jeans', fit=.010, kneefit=.014, hemr=.062, grow=.05)
    P.shoes(col=(.12, .115, .11), sole=(.45, .44, .42))
    P.hands()
    props.phone(P)
    P.heads(lambda m, F, put: hair(m, F, put, 'tail', SAND, thick=.007))
    return P, dict(kind=3, head=.45, chest=.45)


def Ben():      # photographer with a long lens and a rucksack
    P = Person(tall=1.87, wide=1.03, stout=.96, seed=5, face=Face(jaw=.1, long=.6, age=.2, nose=.5, stubble=.7, skin=LIGHT, hair=RED), collar='crew', inner=(.02, .02, .022),
               pose=dict(WIDE, chest=(-.03, .08, 0), hands=[(.035, .125, -.215), (.130, .140, -.130)], elbows=[(.55, -1, .1), (.9, -.8, .25)], grip=('hold', 'hold'), fingers=[(-.25, .40, -.85), (-.35, .80, -.45)], palm=[(-.1, .9, .3), (-.85, .1, -.35)], round=True, head=(0, .06, -.06)))
    P.top('sweat', sleeve=.020, cuffr=.036, cuff=.92, waist=.90, length=-.07, hem=.022, grow=.09, long=.07)
    P.trousers('cargo', fit=.018, hemr=.074, grow=.06)
    P.shoes(col=(.035, .036, .038))
    P.hands()
    props.rucksack(P, (.045, .055, .035))

    def top(m, F, put):
        u = beanie(m, F, put, slouch=.020)
        hair(m, F, put, 'crop', RED, under=u)
        beard(m, F, put, RED, thick=.004)
    P.heads(top)
    props.camera(P)
    return P, dict(kind=0, head=.10, chest=.62)


def Sam():      # shows where the next car will come from
    P = Person(tall=1.83, wide=1.05, stout=1.04, seed=6, face=Face(jaw=.4, nosew=1., lips=1., age=.4, skin=DEEP, hair=BLACK, stubble=.4), inner=(.22, .21, .20), hood=False, open=.7,
               pose=dict(RIGHT, chest=(-.14, .0, -.03), hands=[(.180, -.475, -.080), (.47, -.030, -.430)], elbows=[(.9, -.2, 1), (.4, -1, .3)], grip=(None, 'point'), fingers=[None, (.58, .06, -.81)], palm=[(-1, 0, 0), (-.5, -.8, -.4)], sit=(1, 0), head=(-.38, 0, 0)))
    P.top('soft', trim='sleeves', bulge=BULGE[:1])
    P.trousers('cargo')
    P.shoes(col=(.09, .06, .03))
    P.hands()
    P.heads(lambda m, F, put: hair(m, F, put, 'crop', BLACK, back=.3))
    return P, dict(kind=3, head=.35, chest=.18)


def Mia():      # claps
    P = Person(tall=1.64, woman=1., stout=.96, seed=7, face=Face(woman=1, age=.1, lips=.7, nosew=.4, skin=BROWN, hair=BLACK), collar='crew', inner=(.30, .29, .28),
               pose=dict(LEFT, hands=[(.034, -.235, -.330), (.034, -.225, -.330)], elbows=[(.8, -1, .2)] * 2, grip=('flat', 'flat'), fingers=[(-.05, .62, -.78)] * 2, palm=[(-1, 0, .1)] * 2, round=True, head=(.06, 0, .03)))
    P.top('sweat', trim='sleeves', sleeve=.019, cuffr=.034, cuff=.92, waist=.92, length=-.05, hem=.024, grow=.085)
    P.trousers('jeans', fit=.007, kneefit=.009, hemr=.056, grow=.045)
    P.shoes(col=(.42, .41, .40), sole=(.5, .49, .48))
    P.hands()

    def top(m, F, put):
        u = cap(m, F, put)
        hair(m, F, put, 'tail', BLACK, thick=.006, under=u)
    P.heads(top)
    return P, dict(kind=1)


def Ulf():      # sits in a camp chair beside his cool box
    P = Person(tall=1.79, stout=1.12, belly=.04, seed=8, shoes='boot', face=Face(jaw=.5, full=.5, age=.7, nose=.5, skin=ROSY, hair=GREYH, stubble=.6),
               pose=dict(SEAT, hands=[(.165, -.345, -.255), (.155, -.340, -.270)], elbows=[(.9, -.7, .35)] * 2, grip=('tuck', 'rest'), fingers=[(-.25, -.25, -1)] * 2, palm=[(-.1, -1, .1)] * 2, sit=(1, 1), head=(.12, .05, 0)))
    P.top('rain', trim='yoke', length=-.05, hem=.030, long=.09, pockets=False)
    P.trousers('cargo', fit=.018, hemr=.082, end=.07)
    P.shoes(col=(.06, .045, .03))
    P.hands()
    props.chair(P, (.022, .040, .075))
    props.coolbox(P, (.56, 0, -.10))

    def top(m, F, put):
        u = beanie(m, F, put, slouch=.004)
        hair(m, F, put, 'crop', GREYH, under=u)
    P.heads(top)
    return P, dict(kind=4)


def Ida():      # sits with a mug of something warm
    P = Person(tall=1.62, woman=.9, stout=1.10, seed=9, face=Face(woman=.8, age=1., full=.5, skin=FAIR, hair=WHITEH), hood=False, collar='crew', inner=(.16, .05, .06),
               pose=dict(SEAT, hip=(0, .462, .02), hands=[(.060, -.390, -.300)] * 2, elbows=[(.9, -.8, .3)] * 2, grip=('hold', 'hold'), fingers=[(-.55, .10, -.65)] * 2, palm=[(-.85, 0, .5)] * 2, sit=(.8, .8), round=True, head=(-.10, .06, 0)))
    P.top('puff', sleeve=.024, cuffr=.040, length=-.05, hem=.028, long=.08, pockets=False)
    P.trousers('jeans', fit=.012, kneefit=.014, hemr=.066, end=.07)
    P.shoes(col=(.10, .05, .035))
    P.hands()
    props.mug(P)
    props.chair(P, (.050, .060, .040), seat=.415)
    props.scarf(P, (.22, .19, .15))

    def top(m, F, put):
        hair(m, F, put, 'bob', WHITEH, thick=.010)
        glasses(m, F, put, dark=False)
    P.heads(top)
    return P, dict(kind=4)


def Leo():      # waves
    P = Person(tall=1.78, stout=.90, wide=.97, seed=10, face=Face(jaw=-.2, age=.0, nose=.2, skin=OLIVE, hair=BLACK), collar='crew', inner=(.35, .34, .33),
               pose=dict(LEFT, chest=(.05, -.02, .05), hands=[(.180, -.475, -.105), (.265, .270, -.120)], elbows=[(.9, -.2, 1), (1, -.3, -.1)], grip=(None, 'flat'), fingers=[None, (.05, 1, -.10)], palm=[(-1, 0, 0), (-.1, .1, -1)], sit=(1, 0), head=(0, -.04, .04)))
    P.top('sweat', sleeve=.021, cuffr=.036, cuff=.92, waist=.90, length=-.08, hem=.026, grow=.09, long=.07, bulge=BULGE[:1])
    P.trousers('jeans', fit=.012, kneefit=.016, hemr=.064, grow=.07)
    P.shoes(col=(.03, .03, .032), sole=(.5, .49, .47))
    P.hands()
    P.heads(lambda m, F, put: hair(m, F, put, 'curls', BLACK, thick=.013))
    return P, dict(kind=2)


def Kim():      # explains something to Per
    P = Person(tall=1.72, woman=1., seed=11, face=Face(woman=1, age=.3, nose=.2, cheek=.6, skin=LIGHT, hair=DARKB), hood=False, inner=(.08, .10, .13), open=.7,
               pose=dict(RIGHT, hands=[(.180, -.475, -.105), (.215, -.215, -.325)], elbows=[(.9, -.2, 1), (.6, -1, .25)], grip=(None, 'rest'), fingers=[None, (.10, .55, -.80)], palm=[(-1, 0, 0), (-.75, .6, .1)], sit=(1, 0), head=(.05, 0, .05)))
    P.top('soft', trim='sides', length=-.09, hem=.024, sleeve=.017, bulge=BULGE[:1])
    P.trousers('tights', fit=.008, kneefit=.010, hemr=.055, grow=.035, end=.08)
    P.shoes(col=(.06, .055, .05))
    P.hands()
    P.heads(lambda m, F, put: hair(m, F, put, 'long', DARKB, thick=.009))
    return P, dict(kind=3)


def Per():      # listens, arms folded
    P = Person(tall=1.85, wide=1.04, stout=1.08, belly=.025, seed=12, face=Face(jaw=.7, long=.4, age=.6, nose=.4, brow=.5, skin=FAIR, hair=DARKB, stubble=.35), pose=dict(WIDE, **FOLDED, head=(0, .06, -.05)))
    P.top('rain', trim='plain', sleeve=.022, pockets=False)
    P.trousers('cargo', fit=.018, hemr=.078)
    P.shoes(col=(.07, .042, .022))
    P.hands()

    def top(m, F, put):
        u = cap(m, F, put)
        hair(m, F, put, 'crop', DARKB, under=u)
    P.heads(top)
    return P, dict(kind=0)


def Nora():     # rucksack, thumbs under the straps
    P = Person(tall=1.75, woman=1., stout=.97, seed=13, face=Face(woman=.9, age=.35, jaw=.2, skin=OLIVE, hair=BLACK), hood=False, inner=(.12, .12, .12), open=.6,
               pose=dict(LEFT, hands=[(.165, -.265, -.155)] * 2, elbows=[(1, -.6, .8)] * 2, grip=('fist', 'fist'), palm=[(-.3, 0, 1)] * 2, head=(.08, 0, -.04)))
    P.top('fleece', trim='yoke', sleeve=.018, length=-.06, hem=.018, waist=.95)
    P.trousers('cargo', fit=.012, kneefit=.016, hemr=.066)
    P.shoes(col=(.075, .072, .068))
    P.hands()
    props.rucksack(P, (.10, .028, .022), big=.92)

    def top(m, F, put):
        hair(m, F, put, 'bun', BLACK, thick=.007)
        glasses(m, F, put)
    P.heads(top)
    return P, dict(kind=0)


def Bea():      # both arms up, hops when a car comes
    P = Person(tall=1.66, woman=1., stout=.98, seed=16, face=Face(woman=1, age=.0, lips=.5, cheek=.5, skin=FAIR, hair=RED), hood=False, collar='crew', inner=(.25, .08, .07),
               pose=dict(WIDE, hands=[(.300, .360, -.120), (.270, .385, -.150)], elbows=[(1, -.3, -.15)] * 2, grip=('flat', 'rest'), palm=[(-.1, .1, -1)] * 2, head=(0, -.08, .03)))
    P.top('sweat', trim='sleeves', sleeve=.019, cuffr=.034, cuff=.92, waist=.92, length=-.06, hem=.024, grow=.085)
    P.trousers('tights', fit=.007, kneefit=.009, hemr=.054, grow=.035, end=.08)
    P.shoes(col=(.30, .29, .28), sole=(.5, .49, .48))
    P.hands()
    P.heads(lambda m, F, put: hair(m, F, put, 'tail', RED, thick=.008))
    return P, dict(kind=5)


def Jon():      # pumps his fist
    P = Person(tall=1.82, wide=1.05, stout=1.03, seed=17, face=Face(jaw=.6, age=.25, brow=.3, nose=.2, skin=BROWN, hair=BLACK, stubble=.8), hood=False, inner=(.07, .08, .10), open=.6,
               pose=dict(LEFT, hands=[(.180, -.475, -.105), (.235, .060, -.270)], elbows=[(.9, -.2, 1), (.7, -1, .15)], grip=(None, 'fist'), palm=[(-1, 0, 0), (-.25, 0, 1)], sit=(1, 0), head=(.06, -.03, -.03)))
    P.top('soft', trim='plain', bulge=BULGE[:1])
    P.trousers('jeans', fit=.013, kneefit=.016, hemr=.066)
    P.shoes(col=(.05, .05, .055), sole=(.45, .44, .43))
    P.hands()
    P.heads(lambda m, F, put: hair(m, F, put, 'crop', BLACK, back=.2))
    return P, dict(kind=6)


def Ivo():      # a hot drink; built with the cup at his mouth, the game lowers the arm between sips
    P = Person(tall=1.77, stout=1.08, belly=.03, seed=18, face=Face(jaw=.3, full=.4, age=.6, nose=.4, skin=ROSY, hair=SAND, stubble=.4), collar='stand',
               pose=dict(RIGHT, hands=[(.180, -.475, -.105), (.075, .040, -.240)], elbows=[(.9, -.2, 1), (1, -.8, -.1)], grip=(None, 'hold'), palm=[(-1, 0, 0), (-.8, 0, .6)], sit=(1, 0), head=(0, .02, .02)))
    P.top('puff', sleeve=.026, cuffr=.040, length=-.05, hem=.028, bulge=BULGE[:1])
    P.trousers('cargo', fit=.018, hemr=.078)
    P.shoes(col=(.08, .05, .03))
    P.hands()
    props.cup(P, 1)

    def top(m, F, put):
        u = beanie(m, F, put, slouch=.006)
        hair(m, F, put, 'crop', SAND, under=u)
    P.heads(top)
    return P, dict(kind=7)


def Fay():      # waves a flag on a stick
    P = Person(tall=1.70, woman=1., stout=1.02, seed=19, face=Face(woman=.95, age=.3, nose=.3, lips=.3, skin=OLIVE, hair=DARKB),
               pose=dict(RIGHT, hands=[(.180, -.475, -.105), (.275, .060, -.235)], elbows=[(.9, -.2, 1), (.8, -1, .2)], grip=(None, 'fist'), palm=[(-1, 0, 0), (-.9, 0, .3)], sit=(1, 0), head=(-.05, -.03, 0)))
    P.top('rain', trim='sides', length=-.12, hem=.030, sleeve=.017, bulge=BULGE[:1])
    P.trousers('jeans', fit=.010, kneefit=.013, hemr=.060, grow=.045)
    P.shoes(col=(.09, .06, .04))
    P.hands()
    props.flag(P, 1)

    def top(m, F, put):
        u = cap(m, F, put)
        hair(m, F, put, 'long', DARKB, thick=.007, under=u)
    P.heads(top)
    return P, dict(kind=2)


def Zoe():      # looks down the road, a hand above her eyes
    P = Person(tall=1.73, woman=1., stout=.94, seed=20, face=Face(woman=1, age=.2, long=.3, skin=DEEP, hair=BLACK), hood=False, inner=(.20, .17, .05), open=.5,
               pose=dict(LEFT, hands=[(.215, -.425, .010), (.190, .245, -.185)], elbows=[(1, -.1, .55), (1, -.35, -.1)], grip=('tuck', 'flat'), fingers=[(-.25, -.62, -.75), (-.96, .22, -.10)], palm=[(-1, 0, .1), (0, -1, .15)], sit=(1, 0), head=(0, 0, 0)))
    P.top('fleece', trim='yoke', sleeve=.017, length=-.06, hem=.020, waist=.94)
    P.trousers('cargo', fit=.012, kneefit=.015, hemr=.064)
    P.shoes(col=(.05, .048, .045))
    P.hands()
    P.heads(lambda m, F, put: hair(m, F, put, 'bun', BLACK, thick=.008))
    return P, dict(kind=0, head=.10, chest=.60)


def Max():      # binoculars
    P = Person(tall=1.81, wide=1.02, stout=1.10, belly=.05, seed=21, face=Face(jaw=.2, full=.6, age=.8, nose=.5, skin=FAIR, hair=GREYH), collar='stand', inner=(.10, .11, .08),
               pose=dict(WIDE, hands=[(.110, .160, -.220)] * 2, elbows=[(.8, -1, .1)] * 2, grip=('hold', 'hold'), palm=[(-.9, 0, .45)] * 2, round=True, head=(0, .02, 0)))
    P.top('soft', trim='yoke', length=-.10, hem=.030)
    P.trousers('cargo', fit=.018, hemr=.080)
    P.shoes(col=(.05, .035, .022))
    P.hands()

    def top(m, F, put):
        u = cap(m, F, put)
        hair(m, F, put, 'crop', GREYH, under=u)
        beard(m, F, put, GREYH, thick=.007)
    P.heads(top)
    props.binoculars(P)
    return P, dict(kind=0, head=.10, chest=.60)


def rolf(rain):  # old man; his umbrella is a walking stick until it rains
    arm = dict(hands=[(.180, -.475, -.105), (.235, -.470, -.165)], elbows=[(.9, -.2, 1), (.8, -.3, 1)], grip=(None, 'fist'), fingers=[None, (.05, -.75, -.60)], palm=[(-1, 0, 0), (-.2, -.7, .5)], sit=(1, 1))
    if rain:
        arm = dict(hands=[(.180, -.475, -.105), (.125, -.165, -.265)], elbows=[(.9, -.2, 1), (.6, -1, .2)], grip=(None, 'fist'), fingers=[None, (-.75, .30, -.50)], palm=[(-1, 0, 0), (-.45, 0, .85)], sit=(1, 0))
    P = Person(tall=1.75, stout=1.0, belly=.03, seed=14, face=Face(jaw=.1, age=1., nose=.9, nosew=.3, skin=ROSY, hair=WHITEH), hood=False, inner=(.05, .055, .07), pose=dict(LEFT, chest=(0, .10, .02), **arm, head=(0, -.06, .02)))
    P.top('soft', trim='yoke', length=-.15, hem=.034, bulge=BULGE[:1])
    P.trousers('cargo', fit=.018, hemr=.080)
    P.shoes(col=(.045, .028, .018))
    P.hands()
    props.umbrella(P, 1, rain, (.014, .016, .024))
    P.heads(lambda m, F, put: hair(m, F, put, 'bald', WHITEH))
    return P, dict(kind=0)


def lin(rain):
    arm = dict(hands=[(.245, -.545, -.035), (.180, -.475, -.105)], elbows=[(.6, -.2, 1), (.9, -.2, 1)], grip=('fist', None), fingers=[(0, -.95, -.25), None], palm=[(-1, 0, .1), (-1, 0, 0)], sit=(1, 1))
    if rain:
        arm = dict(hands=[(.115, -.155, -.260), (.180, -.475, -.105)], elbows=[(.6, -1, .2), (.9, -.2, 1)], grip=('fist', None), fingers=[(-.75, .30, -.50), None], palm=[(-.45, 0, .85), (-1, 0, 0)], sit=(0, 1))
    P = Person(tall=1.61, woman=1., stout=.95, seed=15, face=Face(woman=1, age=.35, nose=-.6, nosew=.2, cheek=.8, skin=(.47, .31, .20), hair=BLACK), pose=dict(RIGHT, **arm, head=(0, .02, -.03)))
    P.top('rain', trim='plain', length=-.160, hem=.036, sleeve=.017, bulge=BULGE[1:])
    P.trousers('jeans', fit=.008, kneefit=.010, hemr=.057, grow=.04)
    P.shoes(col=(.05, .05, .055), sole=(.40, .39, .38))
    P.hands()
    props.umbrella(P, 0, rain, (.13, .022, .024))
    P.heads(lambda m, F, put: hair(m, F, put, 'bob', BLACK, thick=.009))
    return P, dict(kind=0)


def Rolf(): return rolf(False)
def RolfRain(): return rolf(True)
def Lin(): return lin(False)
def LinRain(): return lin(True)


ALL = {f.__name__: f for f in (Tom, Ann, Gus, Eva, Ben, Sam, Mia, Ulf, Ida, Leo, Kim, Per, Nora, Rolf, RolfRain, Lin, LinRain, Bea, Jon, Ivo, Fay, Zoe, Max)}


def make(name):
    P, move = ALL[name]()
    m, w = P.data()
    ue = lambda v: [round(float(q) * 100, 2) for q in (-v[2], v[0], v[1])]
    B = P.B
    move = {'elbowL': ue(B.elbow[0]), 'elbowR': ue(B.elbow[1]), 'shoulderL': ue(B.J[0]), 'shoulderR': ue(B.J[1]), 'neck': ue(P.headc + P.headR @ A(0, -.115, .022) * P.headk), 'hip': ue(B.on(0.)), **move}
    # colours only for the pictures of look.py; in the game everybody gets their own
    r = np.random.default_rng(P.seed)
    shell = [(.05, .08, .05), (.14, .03, .025), (.03, .05, .10), (.10, .10, .10), (.20, .09, .02), (.03, .09, .10), (.12, .10, .07)][P.seed % 7]
    legs = [(.05, .07, .13), (.02, .02, .022), (.08, .07, .05), (.09, .12, .17)][P.seed % 4]
    return m, w, move, {SHELL: col(*shell), TRIM: col(.03, .031, .034), LEGS: col(*legs), HAT: col(*[(.12, .03, .03), (.05, .05, .055), (.03, .04, .07)][P.seed % 3])}
