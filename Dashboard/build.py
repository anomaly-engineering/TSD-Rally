"""Draws the "TSD Space Cat" dashboard for the MOZA S09 screen and writes dash\\TSD Space Cat\\TSD Space Cat.mzdash.
Everything is made of plain boxes, circles and text, so there are no picture files to install.
Boxes with a border radius are NOT rounded when filled (only their border is), so round shapes are real circles here.
Each live item listens to as few channels as possible: the screen queues updates and falls behind when it gets too many."""
import json, math, os, re, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
NAME, GUID = 'TSD Space Cat', 'tsCat9Kd4Wm7Xv2Rq8Zb5Hn3Jf6PyLgT'
INK, NIGHT, PANEL, FUR, DARK = '#060A1C', '#060A1C', '#1B2557', '#FF9F43', '#2B1748'
YELLOW, SOFT, WHITE, CARD = '#FFE15A', '#A9B8EE', '#FFFFFF', '#101842'
items, nid = [], [10]

def solid(c): return {'color': c, 'type': 'SOLID'}
def node(kind, name, x, y, w, h, bind=None, rot=0, opacity=100, show=True, bg='#00000000', radius=0, border=0, edge='#00000000'):
    nid[0] += 1
    b = {k: {'methods': [v], 'type': 'METHOD_CHAINING'} for k, v in (bind or {}).items()}
    sides = {f'borders{s}': border for s in ('Top', 'Bottom', 'Left', 'Right')}; cor = {f'radius{s}': radius for s in ('TopLeft', 'TopRight', 'BottomLeft', 'BottomRight')}
    n = {'actions': {}, 'binding': b, 'borderStyle': {'allBorders': border, 'allCornerRadius': radius, 'borderColor': solid(edge), **sides, **cor}, 'children': [],
         'effect': {'blinkDelay': 250, 'blinkEnabled': False, 'blurRadius': 0, 'gravitySensorEnabled': False, 'opacity': opacity,
                    'outerShadow': {'blur': 0, 'color': solid('#00000000'), 'depth': 0, 'direction': 0}, 'rotation': rot},
         'general': {'backgroundColor': solid(bg), 'borderColor': solid(edge), 'borderRadius': radius, 'borderWidth': border, 'height': h, 'locked': False, 'visible': show, 'width': w, 'x': x, 'y': y},
         'id': nid[0], 'macros': {}, 'name': name, 'plugins': [], 'type': kind + '.qml'}
    items.append(n); return n
def rect(name, x, y, w, h, color, bind=None, **k):
    n = node('Rectangle', name, x, y, w, h, bind, bg=color, **k); n['effect']['innerShadow'] = {'blur': 0, 'color': solid('#FFFFFF'), 'size': 0}; return n
def oval(name, x, y, w, h, color, bind=None, **k):
    n = node('Ellipse', name, x, y, w, h, bind, **k); n['effect']['innerShadow'] = {'blur': 0, 'color': solid('#FFFFFF'), 'size': 0}
    n['ellipse'] = {'backgroundColor': solid(color), 'borderColor': solid(color), 'borderWidth': 0}; return n
def disc(name, cx, cy, d, color, bind=None, **k): return oval(name, cx - d // 2, cy - d // 2, d, d, color, bind, **k)
def frame(name, x, y, w, h, r, edge, bw=4): return node('Rectangle', name, x, y, w, h, radius=r, border=bw, edge=edge)
def round_box(name, x, y, w, h, r, color, bind=None, **k):
    rect(name, x + r, y, w - 2 * r, h, color, bind, **k); rect(name, x, y + r, w, h - 2 * r, color, bind, **k)
    for a in (x, x + w - 2 * r):
        for b in (y, y + h - 2 * r): oval(name, a, b, 2 * r, 2 * r, color, bind, **k)
def text(name, x, y, w, h, size, color, sample, bind=None, font='Roboto', weight=700, align='AlignCenter', tint=None):
    b = {}
    if bind: b['text.text'] = bind
    if tint: b['text.fontColor'] = tint
    n = node('Text', name, x, y, w, h, b)
    n['text'] = {'fontColor': solid(color), 'fontFamily': font, 'fontSize': size, 'fontWeight': weight, 'horizontalAlignment': align, 'paddingBottom': 0, 'paddingLeft': 0, 'paddingRight': 0, 'paddingTop': 0,
                 'text': sample, 'verticalAlignment': 'AlignCenter', 'wrapText': False}
    n['textEffect'] = {'shadowBlur': 0, 'shadowColor': solid('#00000000'), 'shadowDepth': 0, 'shadowDirection': 0}; return n
def title(*a, **k): return text(*a, font='DOUYU Font', weight=500, **k)

# ---- channels. V(x) reads one; L(channels, code, else) runs code with C = the shared helpers and a, b, c = the channels in order
CH = {'n1': 'Sector1Time', 'n2': 'Sector2Time', 'pos': 'TrackPositionMeters', 'pct': 'patch/TrackPositionPercent', 'tank': 'Fuel', 'gear': 'Gear', 'kmh': 'SpeedKmh', 'rev': 'CarSettings_CurrentDisplayedRPMPercent', 'slow': 'TimeAbsolute'}
def V(c): return f'Telemetry.get("v1/gameData/{CH[c]}").value'
def L(chans, code, other):
    names = 'abc'[:len(chans)]
    return f"(function({','.join(names)}){{try{{var C=Math.__tsc;return C?({code}):{other}}}catch(e){{return {other}}}}})({','.join(V(c) for c in chans)})"

js = open(os.path.join(HERE, 'catdash.js'), encoding='utf-8').read()
js = re.sub(r'(?m)^\s*//.*$', '', js); js = re.sub(r'(?m)\s+// .*$', '', js); js = re.sub(r'\n\s*', '\n', js).strip()
text('Script', 0, 0, 2, 2, 4, '#000000', '', f"(function(){{try{{{V('slow')}}}catch(e){{}}if(!Math.__tsc){{{js}}}return ''}})()")

# ---- space
rect('Space', 0, 0, 1280, 720, NIGHT)
disc('Nebula', 150, 590, 420, '#5B2E9E', opacity=16); disc('Nebula', 640, 60, 340, '#1F4FA8', opacity=16)
for i, (x, y) in enumerate([(12, 60), (10, 300), (8, 455), (14, 590), (806, 48), (420, 598), (260, 712), (604, 594), (796, 708), (60, 712), (520, 712), (300, 46), (560, 45)]):
    disc('Star', x, y, 3 + i % 3 * 2, [WHITE, '#9FC4FF', '#FFE9A8', '#7F8FC9'][i % 4])

# ---- revs, all along the top. Turns red when it is time for the next gear
rect('Rev back', 16, 10, 1248, 24, '#26315F')
g = node('LinearGauge', 'Revs', 16, 10, 1248, 24, {'linearGauge.value': f"Number({V('rev')})||0", 'linearGauge.gaugeColor': f"(Number({V('rev')})||0)>92?'#FF4438':(Number({V('rev')})||0)>80?'#FFB020':'#6FE3FF'"})
g['linearGauge'] = {'alternateStyle': {'gaugeColor': solid('#FF4438'), 'gaugeImage': '', 'useAlternateStyle': False}, 'backgroundImage': '', 'gaugeAlignment': 'AlignLeft', 'gaugeColor': solid('#6FE3FF'), 'gaugeImage': '', 'gaugeOrientation': 'Horizontal', 'maximum': 100, 'minimum': 0, 'value': 55}
for i in range(1, 10): rect('Rev tick', 16 + int(1248 * i / 10) - 2, 10, 4, 24, NIGHT)

# ---- an arrow that bends as much as the corner does, made of bars and round joints. Only moves when the note changes
def arrow(name, chan, cx, cy, m, bar):
    sz = 'big' if m else 'small'; lens = C_LENS[sz]
    for i, ln in enumerate(lens):
        w = ln; rect(f'{name} bar', -600, 0, w, bar, INK, {'general.x': L([chan], f"C.arrow(a,{m}).x[{i}]+{cx}-{w / 2:g}", '-600'), 'general.y': L([chan], f"C.arrow(a,{m}).y[{i}]+{cy}-{bar / 2:g}", '0'), 'effect.rotation': L([chan], f"C.arrow(a,{m}).r[{i}]", '0')})
    for i in range(len(lens) + 1):
        oval(f'{name} joint', -600, 0, bar, bar, INK, {'general.x': L([chan], f"C.arrow(a,{m}).jx[{i}]+{cx}-{bar / 2:g}", '-600'), 'general.y': L([chan], f"C.arrow(a,{m}).jy[{i}]+{cy}-{bar / 2:g}", '0')})
C_LENS = {'big': [90, 42, 42, 42, 42, 54, 70, 70], 'small': [24, 12, 12, 12, 12, 15, 20, 20]}
def tile(name, chan, x, y, s, cut):
    b = {'general.backgroundColor': L([chan], 'C.tint(a)', "'#33407F'")}
    for i in range(8):      # boxes laid over each other make round corners, as nothing shows that a circle can change colour
        q = math.pi / 2 * i / 7; dx, dy = round(cut * (1 - math.cos(q))), round(cut * (1 - math.sin(q))); rect(name, x + dx, y + dy, s - 2 * dx, s - 2 * dy, '#33407F', b)
def flag(name, chan, x, y, n, s):
    for i in range(n * n):
        if (i % n + i // n) % 2 == 0: rect(name, x + i % n * s, y + i // n * s, s, s, INK, {'general.visible': L([chan], 'C.kind(a)===48', 'false')}, show=False)

def pictures(chan, cx, cy, k):
    on = lambda test: {'general.visible': L([chan], test, 'false')}; z = lambda v: max(1, round(v * k))
    for r in (0, 60, 120): rect('Snowflake', cx - z(110), cy - z(13), 2 * z(110), 2 * z(13), INK, on('C.picture(a)===1'), rot=r, show=False)
    disc('Snowflake middle', cx, cy, 2 * z(34), INK, on('C.picture(a)===1'), show=False)
    for dx, dy, d in ((0, -74, 50), (-46, 0, 58), (46, 0, 58), (-92, 74, 62), (0, 74, 62), (92, 74, 62)): disc('Sand', cx + round(dx * k), cy + round(dy * k), 2 * z(d / 2), INK, on('C.picture(a)===2'), show=False)
    for dy, w in ((-84, 90), (-28, 130), (28, 170), (84, 210)): rect('Road change', cx - z(w / 2), cy + round(dy * k) - z(18), 2 * z(w / 2), 2 * z(18), INK, on('C.picture(a)===3'), show=False)
# ---- the next note, big
frame('Next card', 14, 46, 776, 404, 24, '#3B4A94'); tile('Next tile', 'n1', 36, 68, 340, 36)
arrow('Arrow', 'n1', 206, 238, 1, 36)
text('Sign', 36, 68, 340, 340, 130, INK, '', L(['n1'], 'C.sign(a)', "''")); flag('Flag', 'n1', 106, 138, 5, 40); pictures('n1', 206, 238, 1)
T = lambda what, other="''": L(['n1'], f'C.words(a).{what}', other)
title('Side', 392, 62, 384, 74, 42, YELLOW, '', T('top'))
text('Number', 392, 122, 384, 190, 150, WHITE, '', T('num')); text('Word', 392, 150, 384, 120, 62, WHITE, 'READY', T('mid', "'READY'"))
title('Extra', 392, 286, 384, 48, 25, '#6FE3FF', '', T('sub'))
text('Distance', 392, 326, 384, 84, 58, WHITE, '', L(['n1', 'pos'], 'C.far(a,b)', "''"))
for i, d in enumerate((200, 150, 100, 60, 25)):
    rect('Countdown', 418 + i * 68, 412, 60, 16, '#33407F', {'general.backgroundColor': L(['n1', 'pos'], f"C.near(a,b,{d})", "'#33407F'")})

# ---- the one after it
frame('Then card', 14, 462, 776, 120, 20, '#33407F'); tile('Then tile', 'n2', 168, 472, 100, 16)
arrow('Mini', 'n2', 218, 522, 0, 11); text('Mini sign', 168, 472, 100, 100, 34, INK, '', L(['n2'], 'C.sign(a)', "''")); flag('Mini flag', 'n2', 190, 494, 4, 14); pictures('n2', 218, 522, .29)
title('Then', 22, 482, 140, 80, 23, YELLOW, '', L(['n2'], "C.kind(a)<1?'':a&128?(C.kind(a)<29?'INTO':'PLUS'):'THEN'", "''"))
text('Then text', 272, 474, 378, 96, 28, WHITE, '', L(['n2'], 'C.line(a)', "''")); text('Then gap', 650, 474, 132, 96, 26, SOFT, '', L(['n1', 'n2'], 'C.gap(a,b)', "''"))

# ---- early or late against the average to keep: the rocket drifts off its planet
CX, CY, SPAN = 402, 642, 270
for i in range(-5, 6):
    if i: rect('Second', CX + i * 54 - 2, CY - 9, 4, 18, '#4A5AA8')
rect('Orbit', CX - SPAN, CY - 2, 2 * SPAN, 4, '#4A5AA8')
disc('On time', CX, CY, 62, '#2366B8'); rect('Land', CX - 22, CY - 16, 26, 14, '#3A9E61', rot=20); rect('Land', CX + 2, CY + 6, 18, 11, '#3A9E61', rot=160)
title('Early', 14, CY - 26, 112, 52, 17, SOFT, 'EARLY'); title('Late', 680, CY - 26, 112, 52, 17, SOFT, 'LATE')
def ship(f, name, dx, dy, w, h, color, **k): return f(name, CX + dx, CY + dy, w, h, color, {'general.x': L(['tank', 'n1'], f'C.drift(a,b)*{SPAN / 5:g}+{CX + dx}', str(CX + dx))}, **k)
ship(rect, 'Fin', -19, 12, 38, 9, '#FF3B5C'); ship(oval, 'Flame', -7, 18, 14, 18, '#FFB020'); ship(oval, 'Rocket nose', -12, -34, 24, 40, '#FF3B5C'); ship(rect, 'Rocket', -12, -16, 24, 36, '#F4F7FF'); ship(oval, 'Window', -7, -10, 14, 14, '#2F9BFF')
text('Timing', 232, 676, 340, 40, 24, WHITE, '', L(['tank', 'n1'], 'C.timing(a,b)', "''"), tint=L(['tank', 'n1'], 'C.timeTint(a,b)', "'#FFFFFF'"))

# ---- the cat
rect('Panel', 804, 46, 476, 674, PANEL)
round_box('Bubble', 822, 56, 440, 84, 24, WHITE); rect('Bubble tail', 1026, 124, 28, 28, WHITE, rot=45)
SLOW = ['n1', 'pct']
text('Says', 828, 58, 428, 42, 20, PANEL, 'Waiting for the game', L(['n1', 'n2', 'pct'], 'C.say(a,b,c)[0]', "'Waiting for the game'")); text('Says more', 828, 97, 428, 38, 20, PANEL, '', L(['n1', 'n2', 'pct'], 'C.say(a,b,c)[1]', "''"))
X, Y = 1042, 310
rect('Aerial', X - 3, Y - 166, 6, 30, '#6B7690')
for m in (-1, 1):
    rect('Helmet ear', X + m * 96 - 47, Y - 145, 94, 94, '#F4F7FF', rot=45 + m * 18); rect('Helmet ear inside', X + m * 97 - 30, Y - 129, 60, 60, '#FF8FB8', rot=45 + m * 18)
round_box('Collar', X - 116, Y + 118, 232, 46, 20, '#F4F7FF'); rect('Collar ring', X - 100, Y + 150, 200, 7, '#FF3B5C')
disc('Helmet', X, Y, 296, '#F4F7FF'); disc('Aerial light', X, Y - 164, 20, '#FF3B5C')
for m in (-1, 1): disc('Headset', X + m * 142, Y + 8, 58, DARK); disc('Headset light', X + m * 146, Y + 8, 26, '#22D3C5')
disc('Visor rim', X, Y + 2, 262, '#6B7690'); disc('Visor', X, Y + 2, 246, '#0B1236')
for m in (-1, 1): rect('Ear', X + m * 62 - 28, Y - 88, 56, 56, FUR, rot=45 + m * 14); rect('Ear inside', X + m * 62 - 16, Y - 74, 32, 32, '#FF8FB8', rot=45 + m * 14)
oval('Head', X - 102, Y - 76, 204, 182, FUR)
for dx, h in ((-5, 34), (-27, 24), (17, 24)): rect('Stripe', X + dx, Y - 74, 10, h, '#E07B1F')
for m in (-1, 1): oval('Cheek', X + m * 72 - 17, Y + 34, 34, 20, '#FF8FB8')
def face(f, name, x, y, w, h, color, moods, look=0):
    t = '||'.join(f"m==='{m}'" for m in moods.split(',')); b = {'general.visible': L(SLOW, f"(function(m){{return {t}}})(C.mood(a,b))", 'true' if 'sleep' in moods else 'false')}
    if look: b['general.x'] = L(['n1'], f'{X + x}+C.look(a)*{look}', str(X + x))
    return f(name, X + x, Y + y, w, h, color, b, show='sleep' in moods)
for m in (-1, 1):
    e = m * 42; face(oval, 'Eye', e - 30, -32, 60, 60, WHITE, 'smile,grin,panic'); face(oval, 'Pupil', e - 15, -18, 30, 34, DARK, 'smile,grin', 12); face(oval, 'Small pupil', e - 7, -9, 14, 14, DARK, 'panic', 16); face(rect, 'Shut eye', e - 26, 0, 52, 8, DARK, 'sleep')
    for a, b in ((-40, 0), (0, 0)): pass
    face(rect, 'Shades', e - 40, -28, 80, 40, '#0A0618', 'cool'); face(oval, 'Shades', e - 40, -8, 80, 38, '#0A0618', 'cool'); face(rect, 'Glint', e - 28, -20, 24, 7, '#86CCFF', 'cool')
face(rect, 'Shades bridge', -14, -24, 28, 9, '#0A0618', 'cool')
face(oval, 'Smile', -32, 32, 64, 46, DARK, 'smile,cool'); face(rect, 'Smile cover', -36, 28, 72, 24, FUR, 'smile,cool')
face(oval, 'Grin', -42, 36, 84, 54, DARK, 'grin'); face(rect, 'Teeth', -32, 42, 64, 12, WHITE, 'grin'); face(oval, 'Tongue', -19, 68, 38, 18, '#FF5F7E', 'grin')
face(oval, 'Scream', -24, 38, 48, 58, DARK, 'panic'); face(oval, 'Scream tongue', -15, 74, 30, 18, '#FF5F7E', 'panic'); face(rect, 'Sleepy mouth', -13, 52, 26, 8, DARK, 'sleep')
oval('Nose', X - 13, Y + 26, 26, 17, '#FF5F7E')
rect('Visor shine', X - 104, Y - 62, 62, 12, WHITE, rot=130, opacity=38); rect('Visor shine', X - 82, Y - 48, 34, 8, WHITE, rot=130, opacity=38)
title('Snore', 1194, 168, 80, 50, 24, '#86CCFF', 'Zzz', L(SLOW, "C.mood(a,b)==='sleep'?'Zzz':''", "'Zzz'"))

# ---- gear and speed
frame('Gear card', 818, 486, 168, 222, 20, '#4A5AA8'); text('Gear', 818, 486, 168, 222, 138, WHITE, 'N', f"(function(g){{g=Number(g)||0;return g<0?'R':g>0?''+g:'N'}})({V('gear')})")
text('Speed', 994, 486, 274, 120, 84, WHITE, '0', L(['kmh', 'tank'], 'C.speed(a,b)', "'0'")); title('Unit', 994, 594, 274, 30, 15, SOFT, 'KM/H', L(['tank'], "C.miles(a)?'MPH':'KM/H'", "'KM/H'"))
text('Target', 994, 632, 274, 68, 32, YELLOW, '', L(['tank', 'n1'], 'C.target(a,b)', "''"))

def box(t, **k): return {'actions': {}, 'binding': {}, 'children': [], 'general': {'backgroundColor': solid(k['bg']), 'borderColor': solid('#00000000'), 'borderRadius': 0, 'borderWidth': 0, 'height': 720, 'locked': False, 'visible': True, 'width': 1280, 'x': 0, 'y': 0}, 'id': k['id'], 'macros': {}, 'name': k['name'], 'plugins': [], 'type': t}
screen = box('Screen.qml', bg='#000000', id=1, name='Screen'); screen['effect'] = {'blinkDelay': 250, 'blinkEnabled': False, 'blurRadius': 0, 'gravitySensorEnabled': False, 'opacity': 100, 'rotation': 0}; screen['guides'] = []; screen['image'] = {'src': ''}; screen['children'] = items
win = box('Window.qml', bg='#FF000000', id=0, name=NAME); win['effect'] = {'gravitySensorEnabled': False, 'rotation': 0}; win['imageResources'] = []; win['lastModified'] = int(time.time()); win['version'] = '1.1.1'; win['children'] = [screen]
win['window'] = {'GUID': GUID, 'defaultScreenId': 0, 'idealDeviceInfos': [{'deviceId': 19, 'hardwareVersion': 'RS21-W08-HW SM-DU-V14', 'networkId': 1, 'productType': 'S09 Display'}]}
assert len({i['id'] for i in items}) == len(items) and len(GUID) == 32
out = os.path.join(HERE, 'dash', NAME); os.makedirs(out, exist_ok=True); f = os.path.join(out, NAME + '.mzdash')
open(f, 'w', encoding='utf-8', newline='\n').write(json.dumps(win, indent=1)); print(f, os.path.getsize(f), 'bytes', len(items), 'items', sum(len(i['binding']) for i in items), 'live')
