// The iPhone game's look, brought over from its Metal shaders and made lighter for the web.
const NOISE = `
uniform sampler2D uNoise;
float h21(vec2 p) { vec3 q = fract(vec3(p.xyx) * .1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }
float vnoise(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3. - 2. * f); return textureLod(uNoise, (i + f + .5) / 256., 0.).r; }
float fbm(vec2 p, int n) { float a = .5, s = 0.; for (int i = 0; i < n; i++) { s += a * vnoise(p); p = mat2(.8, .6, -.6, .8) * p * 2.03 + 17.1; a *= .5; } return s; }
float sat(float v) { return clamp(v, 0., 1.); }
float edge(float d, float w, float px) { return 1. - smoothstep(w - px, w + px, abs(d)); }
`;
const FRAME = `
uniform mat4 uVP, uShadowVP; uniform vec4 uHole, uSunC, uFog; uniform vec3 uEye, uSun, uSkyTop, uSkyLow, uBounce, uRim; uniform float uTime, uNight, uWet, uWind, uMap, uExposure, uSat; uniform int uTheme;
`;
const LIGHT = `
uniform highp sampler2DShadow uShadow; uniform float uShadowOn;
float sunlight(vec3 w, vec3 n) {
  if (uShadowOn < .5) return 1.;
  vec4 q = uShadowVP * vec4(w + n * .22, 1.); vec3 p = q.xyz * .5 + .5; if (p.x < .001 || p.y < .001 || p.x > .999 || p.y > .999 || p.z > 1.) return 1.;
  float s = 0., t = 1. / float(textureSize(uShadow, 0).x); for (int i = 0; i < 5; i++) { vec2 o = i == 0 ? vec2(0.) : i == 1 ? vec2(1.2, .5) : i == 2 ? vec2(-.5, 1.2) : i == 3 ? vec2(-1.2, -.5) : vec2(.5, -1.2); s += texture(uShadow, vec3(p.xy + o * t * 1.3, p.z - .0012)); }
  vec2 e = min(p.xy, 1. - p.xy); return mix(1., s / 5., smoothstep(0., .06, min(e.x, e.y)));
}
vec3 finish(vec3 alb, vec3 n, vec3 w, float rough, float metal, vec3 glow, float leaf, float ao) {
  vec3 v = normalize(uEye - w), h = normalize(v + uSun); float nl = dot(n, uSun), lit = sat(mix(nl, nl * .6 + .4, leaf)); if (lit > 0.) lit *= sunlight(w, n);
  vec3 up = mix(uBounce, mix(uSkyLow, uSkyTop, .6), sat(n.y * .5 + .5)), f0 = mix(vec3(.04), alb, metal), dif = alb * (1. - metal * .8);
  float a = max(rough * rough, .02), nh = sat(dot(n, h)), d = nh * nh * (a * a - 1.) + 1., spec = min(a * a / (3.14 * d * d) * .25, 9.), fres = pow(1. - sat(dot(n, v)), 5.);
  vec3 r = reflect(-v, n), env = mix(uSkyLow, uSkyTop, pow(sat(r.y), .55)); env = mix(uBounce, env, smoothstep(-.2, .15, r.y));
  vec3 c = dif * uSunC.rgb * lit * .92 + dif * up * ao + uSunC.rgb * f0 * spec * lit + env * (f0 + (1. - f0) * fres * .7) * (1. - rough) * (1. - rough) * ao + glow;
  vec2 hd = w.xz - uHole.xy; float hl = length(hd); if (uHole.w > 0. && w.y > -.2) { float k = sat(1. - (hl - uHole.z) / (uHole.z * 1.3 + 2.5)); c += alb * uRim * k * k * (.35 + 1.5 * uNight) * (1. - sat(w.y / (uHole.z + 4.))); }
  float dist = length(uEye - w); c = mix(uFog.rgb, c, exp(-max(0., dist - length(uEye - vec3(uHole.x, 0., uHole.y)) * .82) * uFog.w * 1.5));
  c *= uExposure; float y = dot(c, vec3(.2126, .7152, .0722)); c = max(vec3(0.), mix(vec3(y), c, uSat));
  float x = min(c.r, min(c.g, c.b)), o = x < .08 ? x - 6.25 * x * x : .04; c -= o; float peak = max(c.r, max(c.g, c.b)); if (peak > .72) { float np = 1. - .0784 / (peak - .44); c *= np / peak; float g = 1. - 1. / (.12 * (peak - np) + 1.); c = mix(c, vec3(np), g); }
  return pow(c, vec3(1. / 2.2));
}
`;

const THING_PLACE = `
layout(location=0) in vec3 aP; layout(location=1) in vec4 aN; layout(location=2) in vec2 aUV; layout(location=3) in vec4 aC; layout(location=4) in uvec4 aM;
uniform highp usampler2D uInst; uniform int uBase;
vec4 r0, r1, r2; uint gTint, gModel, gHole; float gAnim, gGhost, gGlow, gSeed;
void fetch() { int id = uBase + gl_InstanceID; ivec2 t = ivec2((id & 127) * 8, id >> 7); r0 = uintBitsToFloat(texelFetch(uInst, t, 0)); r1 = uintBitsToFloat(texelFetch(uInst, t + ivec2(1, 0), 0)); r2 = uintBitsToFloat(texelFetch(uInst, t + ivec2(2, 0), 0)); uvec4 a = texelFetch(uInst, t + ivec2(6, 0), 0), b = texelFetch(uInst, t + ivec2(7, 0), 0); gTint = a.x; gAnim = uintBitsToFloat(a.y); gGhost = uintBitsToFloat(a.z); gGlow = uintBitsToFloat(a.w); gModel = b.y; gSeed = uintBitsToFloat(b.z); gHole = b.w; }
void hinge(inout vec3 p, inout vec3 n, float y, float z, float g) { float c = cos(g), s = sin(g); vec2 q = vec2(p.y - y, p.z - z); p.y = y + q.x * c - q.y * s; p.z = z + q.x * s + q.y * c; q = n.yz; n.y = q.x * c - q.y * s; n.z = q.x * s + q.y * c; }
void swivel(inout vec3 p, inout vec3 n, float x, float z, float g) { float c = cos(g), s = sin(g); vec2 q = vec2(p.x - x, p.z - z); p.x = x + q.x * c + q.y * s; p.z = z - q.x * s + q.y * c; q = n.xz; n.x = q.x * c + q.y * s; n.z = -q.x * s + q.y * c; }
void dial(inout vec3 p, inout vec3 n, vec2 at, float g) { float c = cos(g), s = sin(g); vec2 q = p.xy - at; p.xy = at + vec2(q.x * c - q.y * s, q.x * s + q.y * c); q = n.xy; n.xy = vec2(q.x * c - q.y * s, q.x * s + q.y * c); }
void person(inout vec3 p, inout vec3 n, uint a) {
  uint pose = gHole >> 8 & 15u; float v = float(gHole >> 16 & 255u) * .02, sit = float(gHole >> 24) / 255., w = gAnim, u = uTime + gSeed * 40., go = smoothstep(.02, .5, v), run = smoothstep(1.9, 3.6, v), A = go * min(.88, .33 + .125 * v), sw = sin(w), side = (a & 1u) == 1u ? 1. : -1.;
  if (a <= 4u) { float hip = A * sw * side - run * .18, knee = (.95 + .75 * run) * go * max(0., sin((side > 0. ? w : w + 3.14159) - .9)) + .1 * go; hip = mix(hip, -1.5, sit); knee = mix(knee, 1.5, sit); if (a >= 3u) hinge(p, n, .45, 0., knee); hinge(p, n, .82, 0., hip); }
  else {
    float lean = run * .2 + go * .035 - sit * .06 + (pose == 2u ? .1 : 0.), breathe = (1. - go) * sin(u * 1.7) * .012, tw = .16 * A * sw * (1. - sit);
    if (a >= 5u && a <= 8u) { float arm = -A * .85 * sw * side + breathe * 3., fore = -(.22 + .25 * go + run * 1.05); if (pose == 2u) { arm = -2.55 + .38 * sin(w * 1.3 + side); fore = -.45 + .4 * sin(w * 1.7 + side * 2.); } if (a >= 7u) hinge(p, n, .99, 0., fore); hinge(p, n, 1.27, 0., arm); }
    else if (a == 10u) swivel(p, n, 0., 0., (1. - .75 * go) * .5 * sin(u * .6));
    swivel(p, n, 0., 0., a == 10u ? 0. : tw); hinge(p, n, .82, 0., lean); p.y += breathe * (p.y - .82);
  }
  p.y -= .82 * (1. - cos(A * sw)) * (1. - run * .7) * (1. - sit) - run * .07 * abs(cos(w));
}
void dog(inout vec3 p, inout vec3 n, uint a) { float v = float(gHole >> 16 & 255u) * .02, w = gAnim, u = uTime + gSeed * 40., go = smoothstep(.02, .6, v); if (a == 11u || a == 12u) hinge(p, n, .34, p.z > -.04 ? .26 : -.34, go * .5 * (a == 11u ? 1. : -1.) * sin(w)); else if (a == 10u) hinge(p, n, .5, .3, .06 * go * sin(w * 2.)); else if (a == 13u) { float g = sin(u * 11.) * .55, c = cos(g), s = sin(g); vec2 q = vec2(p.x, p.y - .58); p.x = q.x * c - q.y * s; p.y = .58 + q.x * s + q.y * c; } p.y += go * .035 * abs(sin(w)); }
void beast(inout vec3 p, inout vec3 n, uint a, vec2 at, float pad) {
  float w = gAnim, u = uTime + gSeed * 40., v = float(gHole >> 16 & 255u) * .02, go = smoothstep(.02, .5, v), much = pad * .01, fast = (pad - 128.) / 50., bob = go * abs(sin(w)) * min(.1, .035 * at.x), nod = .7 * go * sin(w * 2.) + .6 * sin(u * .9);
  if (a == 18u) hinge(p, n, at.x, at.y, go * much * sin(w)); else if (a == 19u) hinge(p, n, at.x, at.y, -go * much * sin(w));
  else if (a == 20u) { hinge(p, n, at.x, at.y, much * nod); swivel(p, n, 0., at.y, much * 1.4 * sin(u * .53)); p.y += bob; }
  else if (a == 21u) { hinge(p, n, at.x, at.y, much * pow(max(0., sin(u * 1.3)), 3.) + .1 * nod); swivel(p, n, 0., at.y, .14 * sin(u * .53)); p.y += bob; }
  else if (a == 22u) { swivel(p, n, 0., at.y, much * sin(u * 1.9 + (p.z - at.y) * .22)); p.y += bob; } else if (a == 23u) p.y += much * go * abs(sin(w));
  else if (a == 24u) swivel(p, n, at.x, at.y, fast * uTime + gSeed * 6.); else if (a == 25u) dial(p, n, at, fast * uTime + gSeed * 6.); else if (a == 26u) dial(p, n, at, much * sin(u * 1.1)); else if (a == 27u) p.y += much * sin(u * 1.7 + p.x * .05);
}
void animate(inout vec3 p, inout vec3 n) {
  uint a = aM.y; float pad = float(aM.w); if (gModel == 51u) { dog(p, n, a); return; } if (a == 0u) return;
  if (a <= 10u) { float k = pad > 0. ? pad / 8. : 1.; p /= k; person(p, n, a); p *= k; } else if (a >= 18u) beast(p, n, a, aUV, pad);
  else if (a == 14u) { if ((gHole & 256u) == 0u) return; float r = pad * .01; hinge(p, n, r, (aC.a * 255. - 128.) / 20., gAnim / max(r, .05)); }
  else if (a == 17u) { float k = max(0., p.y - 1.4) * .02 * uWind; p.x += sin(uTime * 1.3 + p.y * .6 + gSeed * 40.) * k; p.z += cos(uTime * 1.7 + p.x + gSeed * 23.) * k * .7; }
  else { float g = a == 16u ? gAnim * 1.4 : gAnim * .22, y = a == 16u ? 10.2 : 9.46, sq = a == 16u ? 1. : .86, c = cos(g), s = sin(g); vec2 q = vec2(p.x, (p.y - y) / sq); p.x = q.x * c - q.y * s; p.y = y + (q.x * s + q.y * c) * sq; q = n.xy; n.x = q.x * c - q.y * s; n.y = q.x * s + q.y * c; }
}
vec3 place(vec3 p) { vec4 q = vec4(p, 1.); return vec3(dot(r0, q), dot(r1, q), dot(r2, q)); }
`;

const HEAD = '#version 300 es\nprecision highp float; precision highp int; precision highp usampler2D;\n';
export const thing = [HEAD + FRAME + THING_PLACE + `
out vec3 vW, vN, vL, vLN; out vec2 vUV; flat out vec3 vC; flat out uint vMat, vModel, vHole; flat out vec4 vI;
void main() { fetch(); vec3 p = aP, n = aN.xyz; animate(p, n); vec3 tint = vec3(gTint & 255u, gTint >> 8 & 255u, gTint >> 16 & 255u) / 255., c = aC.rgb * mix(vec3(1.), tint, max(0., aN.w)); vC = c * (c * (c * .305306011 + .682171111) + .012522878);
  vW = place(p); vN = vec3(dot(r0.xyz, n), dot(r1.xyz, n), dot(r2.xyz, n)); if (aM.x == 28u) vN = n; vL = p; vLN = n; vUV = aUV; vMat = aM.x; vModel = gModel; vHole = gHole; vI = vec4(gAnim, gGhost, gGlow, gSeed); gl_Position = uVP * vec4(vW, 1.); }`,
HEAD + FRAME + NOISE + LIGHT + `
in vec3 vW, vN, vL, vLN; in vec2 vUV; flat in vec3 vC; flat in uint vMat, vModel, vHole; flat in vec4 vI; out vec4 oC;
vec3 lit(vec2 id, float seed) { float r = h21(id + seed * 91.); return mix(vec3(1., .62, .30), vec3(.75, .85, 1.), step(.72, r)) * (.5 + .7 * r); }
void main() {
  vec3 view = normalize(vW - uEye), N = normalize(vN), c = vC; if (dot(vN, view) > 0. && vMat != 28u) N = -N;
  if (vI.y > .013) { vec2 q = mod(gl_FragCoord.xy, 4.); float d = fract(52.9829189 * fract(dot(floor(gl_FragCoord.xy), vec2(.06711056, .00583715)))); if (d < vI.y) discard; }
  vec3 alb = c * .88, glow = vec3(0.), n = N; float rough = .5, metal = 0., leaf = 0., seed = vI.w, ao = 1.; vec2 uv = vUV, fw = fwidth(uv); float w = max(fw.x, fw.y) + 1e-4, far = smoothstep(.25, .7, w);
  float grime = .88 + .17 * vnoise(vL.xy * .7 + vL.z * .6 + seed * 9.);
  if (vMat >= 1u && vMat <= 6u && vMat != 5u && abs(vLN.y) < .6) {
    vec2 g = floor(uv), q = fract(uv), lo, hi; vec3 body = c * .82 * grime, frame = vec3(.7); rough = .78; bool glassy = vMat == 1u || vMat == 4u;
    if (vMat == 1u) { lo = vec2(.035, .16); hi = vec2(.965, .97); body = c * .22; frame = vec3(.16, .18, .22); } else if (vMat == 4u) { lo = vec2(.02, .30); hi = vec2(.98, .84); frame = vec3(.3); } else if (vMat == 2u) { lo = vec2(.2, .24); hi = vec2(.8); frame = vec3(.82); }
    else if (vMat == 3u) { lo = vec2(.22, .18); hi = vec2(.78, .80); frame = vec3(.75, .7, .62); vec2 m = uv * vec2(8., 17.); m.x += .5 * mod(floor(m.y), 2.); vec2 e = .5 - abs(fract(m) - .5); float mo = (1. - smoothstep(.06, .12 + w * 9., min(e.x * 2., e.y))) * (1. - far); body = mix(c * vec3(.72, .42, .33) * mix(.72 + .5 * h21(floor(m)), .97, far), c * vec3(.62, .58, .54), mo * .8) * grime; }
    else { lo = vec2(.24, .34); hi = vec2(.76); frame = vec3(.86); if (N.z > .5 && g.y == 0. && g.x == 1.) { lo = vec2(.28, 0.); hi = vec2(.72, .64); } body = c * .85 * mix(.9 + .1 * smoothstep(0., .25, fract(uv.y * 13.)), .97, far) * grime; }
    vec2 e = min(q - lo, hi - q); float in_ = min(e.x, e.y), pane = smoothstep(-w, w, in_), fr = glassy ? 0. : pane * (1. - smoothstep(.035 - w, .035 + w, in_)); vec2 k = (q - lo) / (hi - lo);
    if (!glassy && vMat != 2u) fr = max(fr, pane * edge(k.y - .5, .025, w)); if (!glassy) fr = max(fr, pane * edge(k.x - .5, .025, w));
    float on = step(h21(g + seed * 53. + .5), uNight * .62), blind = step(1. - .7 * step(.62, h21(g * 1.7 + seed * 37.)) * h21(g + 3.), k.y); vec3 room = mix(vec3(.10, .12, .15), vec3(.32, .30, .27), blind * .8) * (.7 + .6 * h21(g + seed)); if (glassy) room = room * .5 + mix(vec3(.32, .45, .52), c, .45) * .13;
    alb = mix(body, room, pane * (1. - fr)); alb = mix(alb, frame * .8, fr); glow = lit(g, seed) * on * pane * (1. - fr) * (.03 + uNight * 1.3); rough = mix(rough, .08, pane * (1. - fr)); if (glassy) metal = .35 * pane; if (vL.y < .35 && vMat != 1u) alb *= .6;
  } else if (vMat == 5u && abs(vLN.y) < .6) {
    alb = c * .82 * grime; if (abs(vLN.z) > .6 && vLN.z > 0.) { float a = smoothstep(.56, .575, uv.y) * smoothstep(.78, .765, uv.y); vec2 k = vec2(fract(uv.x * 4.), (uv.y - .06) / .5); if (a > 0.) alb = mix(c * .9, vec3(.9), smoothstep(-w * 9., w * 9., sin(uv.x * 56.5))) * (.75 + .4 * (uv.y - .56) / .22); else if (uv.y > .06 && uv.y < .56 && k.x > .05 && k.x < .95) { alb = vec3(.22, .2, .17) * (.6 + .6 * k.y); glow = vec3(1., .74, .42) * (.10 + uNight * 1.2) * (.5 + .5 * k.y); rough = .07; } else if (uv.y > .8) alb = c * .7; }
  } else if (vMat == 7u) { vec2 q = vec2(fract(uv.x), uv.y); if (q.y > .46 && q.y < .86 && q.x > .06 && q.x < .94) { alb = vec3(.09, .11, .14); glow = lit(floor(uv), seed) * uNight * .8; rough = .06; } else { alb = c * .85; if (abs(q.y - .34) < .03) alb = vec3(.85); rough = .28; }
  } else if (vMat == 8u || vMat == 13u || vMat == 14u) {
    vec2 q = uv - .5; float t = uTime * .35 + seed * 9.; vec3 a = .5 + .5 * cos(6.283 * (seed + vec3(0., .33, .67))), b = .5 + .5 * cos(6.283 * (seed + .4 + vec3(0., .33, .67)));
    if (abs(vLN.y) > .6) alb = vec3(.2);
    else if (vMat == 13u) { float r = length(q * vec2(1.1, 1.)), g = exp(-abs(r - .3) * 60.) + exp(-abs(r - .38 - .02 * sin(t * 5.)) * 60.) * (.5 + .5 * sin(atan(q.y, q.x) * 6. + uTime * 3.)), cup = max(abs(q.x) - .12, abs(q.y + .02) - .1); g += exp(-abs(cup) * 90.) * 1.2; alb = vec3(.02); glow = (a * g * 1.1 + b * exp(-abs(max(abs(q.x), abs(q.y)) - .46) * 70.)) * (.7 + 3.4 * uNight); rough = .2; }
    else { float ang = atan(q.y, q.x), r = length(q * vec2(vMat == 8u ? 1.9 : 1., 1.)); vec3 bg = mix(a, vec3(.95, .93, .9), .25) * (.65 + .5 * uv.y); bg = mix(bg, b, step(r, .26 + .05 * cos(ang * 5. + t))); bg = mix(bg, vec3(.98), step(r, .15)); bg = mix(bg, vec3(.01, .005, .03), step(r, .11)); bg = mix(bg, vec3(.95), step(.46, max(abs(q.x), abs(q.y)))); alb = bg * .8; rough = .35; glow = bg * (vMat == 8u ? 1.1 : .25) * uNight; }
  } else if (vMat == 9u || (vMat >= 1u && vMat <= 6u)) { alb = mix(vec3(.30, .30, .32), c, .25) * (.75 + .4 * vnoise(vL.xz * 1.4 + seed)); rough = .93; if (uTheme == 2) alb = mix(alb, vec3(.82, .86, .93), smoothstep(.3, .5, fbm(vL.xz * .4, 2)));
  } else if (vMat == 10u) { float q = uv.y * 2.6; alb = c * (.6 + .5 * vnoise(vec2(uv.x * 1.6 + floor(q) * 7., uv.y * 22.))) * (1. - .6 * smoothstep(.44, .5, abs(fract(q) - .5))); rough = .75;
  } else if (vMat == 29u) { alb = c * (.6 + .5 * vnoise(vec2((vL.x + vL.z) * 5., vL.y * 1.3 + vL.x * 3.))); rough = .8;
  } else if (vMat == 11u) { vec2 q = uv * vec2(2.6, 2.2); q.x += .5 * mod(floor(q.y) + 90., 2.); vec2 e = fract(q); float k = 1. - smoothstep(.15, .5, w * 2.4); alb = c * mix(.82, (.62 + .45 * h21(floor(q) + seed * 11.)) * (.6 + .5 * smoothstep(0., .16, e.y)), k); rough = .72; if (uTheme == 2 && vLN.y > .3) alb = mix(alb, vec3(.82, .86, .93), smoothstep(.35, .5, fbm(vL.xz * .5 + 3., 2)));
  } else if (vMat == 12u) { alb = mix(c, vec3(.92), smoothstep(.5 - w, .5 + w, abs(fract(uv.y * .8) - .5) * 2.)) * .9; rough = .42;
  } else if (vMat == 15u) { alb = c * .72; rough = .62; leaf = uTheme == 2 ? .2 : .6; ao = .55 + .45 * smoothstep(0., 3., vL.y); if (uTheme == 3) glow = c * .05;
  } else if (vMat == 16u) { alb = c * .025 + .008; rough = .05; metal = .1;
  } else if (vMat == 17u) { alb = c * .78; rough = .24; if (vL.y < .7) alb = mix(alb, vec3(.16, .14, .12), smoothstep(.75, .3, vL.y) * .22);
  } else if (vMat == 18u) { alb = c * .9; metal = .6; rough = .4;
  } else if (vMat == 23u) { alb = c * vec3(1., .86, .6); metal = .85; rough = .3; glow = alb * .12;
  } else if (vMat == 19u) { alb = c * .8; rough = .85;
  } else if (vMat == 20u) { vec2 p = vW.xz; alb = vec3(.02, .26, .34); rough = .08; n = normalize(N + vec3(sin(p.x * 5. + uTime * 2.1) + sin(p.y * 7. - uTime * 1.6), 0., cos(p.y * 5. + uTime * 1.9)) * .05);
  } else if (vMat == 21u) { float k = 1., low = .06; if (vModel == 13u) k = float(int(floor((vL.y - 2.5) / .4)) == int(floor(vI.x + .5))); else if (uv.y < -5.) { int q = int(uv.x + .5); uint on = vHole >> 12 & 15u; low = .02; if ((vHole & 256u) == 0u) k = 0.; else if (q == 3) { k = float(on & 1u); low = .02 + .3 * uNight; } else if (q < 3) k = float((on & uint(q == 1 ? 2 : 4)) != 0u); else k = float((on & 8u) != 0u && (fract(uTime * 2.2) < .5) == (q == 4)); } alb = c * .7; glow = c * (.5 + 5.5 * uNight) * mix(low, 1., k); if (vModel == 13u && k > 0.) glow = c * (2.6 + 3. * uNight); rough = .3;
  } else if (vMat == 22u) { alb = c * .8; rough = .88; leaf = .16; } else if (vMat == 24u) { alb = c * .86; rough = .24; leaf = .22; } else if (vMat == 30u) { alb = c * .9; rough = .55; leaf = .3; }
  else if (vMat == 25u) { alb = c * (.6 + .5 * fbm(vL.xz * 1.3 + vL.y * .9, 3)); rough = .88; }
  else if (vMat == 26u) { float e = pow(1. - sat(abs(dot(N, view))), 2.); alb = c * .35; rough = .1; glow = c * (.12 + .5 * e) * (.4 + 1.8 * uNight); leaf = .6; }
  else if (vMat == 27u) { alb = c * .8; rough = .18; glow = c * (.16 + .95 * uNight + seed * 1.4); leaf = .1; }
  else if (vMat == 28u) { float y = uv.y * uv.y * vI.x, g = fbm(vec2(uv.x * 7., y * 1.4), 3); vec3 rock = mix(vec3(.20, .13, .09), vec3(.10, .075, .07), sat(y * .3)) * (.75 + .35 * sin(y * 2.6 + g * 5.)) * (.6 + .7 * g); alb = rock * exp(-y * .28); glow = c * (exp(-y * 1.7) * .22 + .012 * exp(-y * .3)) * (1. + 1.5 * uNight); rough = .95; ao = exp(-y * .5); }
  else { alb *= grime; rough = .55; }
  if (vI.z > 0.) { float k = 1. - vI.z; alb *= k * k; glow = glow * k + uRim * .10 * vI.z * k; rough = .9; }
  if (vMat != 28u && vMat != 27u) ao *= .62 + .38 * smoothstep(-.2, 2.6, vW.y);
  oC = vec4(finish(alb, n, vW, rough, metal, glow, leaf, ao), 1.);
}`];

export const shadow = [HEAD + `uniform mat4 uVP; uniform float uTime, uWind;` + THING_PLACE + `void main() { fetch(); vec3 p = aP, n = aN.xyz; animate(p, n); gl_Position = uVP * vec4(place(p), 1.); if (vec3(gModel).x >= 200.) gl_Position = vec4(2., 2., 2., 1.); }`, HEAD + `void main() {}`];

export const ground = [HEAD + FRAME + `out vec3 vW; void main() { vec2 q = vec2(gl_VertexID & 1, gl_VertexID >> 1); if (gl_InstanceID == 0) vW = vec3(q.x * uMap, 0., q.y * uMap); else vW = vec3(mix(-900., uMap + 900., q.x), -1.6, mix(-900., uMap + 900., q.y)); gl_Position = uVP * vec4(vW, 1.); }`,
HEAD + FRAME + NOISE + LIGHT + `
in vec3 vW; out vec4 oC; uniform sampler2D uGA, uGB, uGC; uniform usampler2D uGK; uniform int uGround;
vec3 lawn(vec2 p) {
  float n = fbm(p * .35, 3), m = vnoise(p * 9.), k = fbm(p * 2.3, 2); int t = uTheme;
  if (t == 2) return vec3(.80, .85, .93) * (.9 + .12 * n); if (t == 4) return mix(vec3(.60, .36, .19), vec3(.74, .50, .29), n) * (.88 + .2 * m);
  if (t == 5) { vec2 c = floor(p * 3.2); float s = step(.86, h21(c)) * step(length(fract(p * 3.2) - .5), .3), q = h21(c + 7.); vec3 g = mix(vec3(.42, .72, .44), vec3(.62, .84, .56), n); return mix(g, q < .33 ? vec3(1., .21, .48) : q < .66 ? vec3(1., .75, .07) : vec3(.21, .63, 1.), s); }
  if (t == 6) return mix(mix(vec3(.10, .125, .075), vec3(.20, .22, .11), n), mix(vec3(.16, .105, .075), vec3(.27, .17, .10), n), smoothstep(.4, .6, fbm(p * .22 + 9., 3))) * (.74 + .5 * m);
  if (t == 7) return mix(mix(vec3(.045, .15, .03), vec3(.13, .29, .05), n), vec3(.23, .17, .08), smoothstep(.45, .65, fbm(p * .3 + 5., 3)) * .65) * (.7 + .55 * m);
  vec3 lo = t == 3 ? vec3(.035, .10, .075) : t == 1 ? vec3(.13, .27, .06) : t == 8 ? vec3(.12, .30, .06) : vec3(.085, .20, .045), hi = t == 3 ? vec3(.06, .19, .13) : t == 1 ? vec3(.215, .36, .095) : t == 8 ? vec3(.24, .43, .10) : vec3(.18, .31, .075);
  return mix(lo, hi, sat(n * .9 + k * .5 - .1)) * (.72 + .5 * m) * (.93 + .12 * (t == 0 || t == 1 || t == 8 ? .5 + .5 * sign(sin(p.x * 1.57)) : .5));
}
vec3 paving(vec2 p, float px) {
  int t = uTheme; vec2 s = t == 5 || t == 8 ? vec2(2.) : t == 6 ? vec2(.9, .55) : t == 7 ? vec2(1.3, 1.1) : t == 3 ? vec2(1.1, .55) : t == 4 ? vec2(.7, .35) : vec2(.7), q = p / s; q.x += .5 * mod(floor(q.y), 2.); vec2 i = floor(q), g = (fract(q) - .5) * s, d = s * .5 - abs(g); float fade = 1. - smoothstep(.1, .35, px), j = (1. - smoothstep(.012, .03 + px, min(d.x, d.y))) * fade; bool odd = mod(i.x + i.y, 2.) < 1.;
  vec3 c = t == 1 ? vec3(.66, .56, .43) : t == 2 ? vec3(.62, .66, .73) : t == 3 ? vec3(.085, .08, .14) : t == 4 ? vec3(.55, .32, .20) : t == 5 ? (odd ? vec3(.88, .52, .64) : vec3(.90, .78, .80)) : t == 6 ? vec3(.27, .255, .31) : t == 7 ? vec3(.44, .42, .28) : t == 8 ? (odd ? vec3(.80, .60, .36) : vec3(.86, .76, .56)) : vec3(.46, .44, .42);
  if (t == 2) c = mix(c, vec3(.82, .86, .93), smoothstep(.42, .6, fbm(p * .5, 3))); return c * (.92 + .15 * mix(.5, h21(i), fade)) * (.84 + .28 * fbm(p * 1.1, 3)) * (1. - .36 * j);
}
vec3 tarmac(vec2 p) { int t = uTheme; float n = fbm(p * .5, 3), g = vnoise(p * 34.); vec3 a = t == 2 ? vec3(.17, .18, .21) : t == 3 ? vec3(.022, .022, .04) : t == 4 ? vec3(.36, .23, .15) : t == 5 ? vec3(.17, .075, .055) : t == 6 ? vec3(.075, .068, .088) : t == 7 ? vec3(.27, .19, .115) : t == 8 ? vec3(.105, .098, .118) : vec3(.062, .064, .072); return a * (.74 + .4 * n + .22 * (g - .5)); }
vec3 water(vec2 p, float in_, out vec2 b) { int t = uTheme; b = vec2(0.); for (int i = 0; i < 3; i++) { float g = float(i) * 2.2 + .7, k = .9 * pow(1.8, float(i)); vec2 d = vec2(cos(g), sin(g)); b += d * cos(dot(p, d) * k + uTime * (1.1 + .5 * float(i)) + vnoise(p * .55) * 4.) * .035; }
  vec3 deep = t == 3 ? vec3(.01, .02, .05) : t == 5 ? vec3(.5, .22, .4) : t == 1 || t == 7 ? vec3(.01, .17, .22) : t == 6 ? vec3(.02, .055, .03) : t == 4 ? vec3(.5, .32, .17) : vec3(.012, .1, .17), shoal = t == 3 ? vec3(.03, .05, .09) : t == 5 ? vec3(.85, .5, .65) : t == 1 || t == 7 ? vec3(.10, .46, .44) : t == 6 ? vec3(.10, .17, .06) : t == 4 ? vec3(.6, .4, .2) : vec3(.09, .30, .34); vec3 a = mix(shoal, deep, smoothstep(0., 9., in_)); if (t == 4) return a * (.8 + .3 * fbm(p * .06, 3)); float foam = sat(smoothstep(.55 + .3 * sin(uTime * .9 + p.x * .3 + p.y * .2), .05, in_) * .8); return mix(a, vec3(.86), foam); }
void main() {
  vec2 p = vW.xz, b = vec2(0.); float px = clamp(length(fwidth(p)) * .7, .002, 1.), rough = .85, wet = 0.; vec3 a, glow = vec3(0.);
  if (vW.y < -1.) { if (all(greaterThan(p, vec2(0.))) && all(lessThan(p, vec2(uMap)))) discard; vec2 q = max(max(-p, p - uMap), 0.); a = water(p, max(q.x, q.y), b); rough = uTheme == 4 ? .95 : .1; oC = vec4(finish(a, normalize(vec3(-b.x, 1., -b.y)), vW, rough, 0., glow, 0., 1.), 1.); return; }
  if (uHole.w > 0. && distance(p, uHole.xy) < uHole.z) discard;
  vec2 uv = p / uMap; vec4 A = textureLod(uGA, uv, 0.); uvec2 K = textureLod(uGK, uv, 0.).xy; int rk = int(K.y & 15u), fl = int(K.y >> 4), ak = A.w < 0. ? int(K.x & 15u) : uGround; float d = A.x, walk = rk == 1 ? 1.6 : 0.; vec3 paint = uTheme == 3 ? vec3(.1, .55, .6) : vec3(.74);
  if (rk > 0 && d < walk) {
    if (d > 0.) { a = paving(p, px); a = mix(a, vec3(.55, .54, .53) * (uTheme == 3 ? .35 : 1.), smoothstep(.22 + px, .22, d)); rough = .75; wet = .6; }
    else { vec4 B = textureLod(uGB, uv, 0.); a = tarmac(p); float line = 0., c2 = B.x * B.x - B.y * B.y, c = A.y; if (A.z > ((fl & 1) == 1 ? 5. : .6)) line = edge(c, .07, px) * smoothstep(-.1, .1, c2); if ((fl & 1) == 1) { float z = A.z; if (z > 1.9 && z < 3.9) line = max(line, step(d, -.3) * (1. - smoothstep(.27 - px, .27 + px, abs(fract(c) - .5)))); line = max(line, edge(z - 4.6, .12, px) * step(d, -.3) * step(0., c)); } line *= .55 + .4 * smoothstep(.25, .6, vnoise(p * 1.9)); a = mix(a, paint * .95, line); if (uTheme == 3) glow = paint * line * .5; rough = .8; wet = 1.; if (uTheme == 2) a = mix(a, vec3(.78, .82, .9), sat(smoothstep(.4, .6, fbm(p * .6, 3)) + smoothstep(-.7, 0., d) * .8)); }
  } else if (ak == 1) { a = paving(p, px); rough = .75; wet = .8; } else if (ak == 2) { a = tarmac(p) * 1.35 + .012; wet = 1.; } else if (ak == 3) { float n = fbm(p * .45, 3); a = mix(vec3(.52, .40, .24), vec3(.74, .61, .40), n) * (.94 + .06 * sin(p.x * 5. + p.y * 2. + n * 14.)); if (uTheme == 2) a = mix(a, vec3(.8, .84, .92), .8); if (uTheme == 3) a *= .4; } else if (ak == 4) { a = water(p, -A.w, b); rough = .1; } else if (ak == 5) { float r = sin(p.x * 4.2 + fbm(p * .3, 2) * 1.4); a = mix(vec3(.20, .125, .07), vec3(.34, .42, .10), smoothstep(-.35, .35, r)); } else { a = lawn(p); if (A.w < .6 && A.w >= 0.) a *= .82 + .18 * smoothstep(0., .6, A.w); }
  if (uHole.w > 0.) { vec2 q = p - uHole.xy; float e = length(q) - uHole.z, k = sat(1. - e / (.35 + uHole.z * .16)); if (k > 0.) { float cr = abs(fract(atan(q.y, q.x) * (3.5 + floor(uHole.z)) + fbm(p * 1.3, 2) * 1.6) - .5); a *= (1. - .4 * k * k) * (1. - .6 * k * smoothstep(.09, 0., cr)); } }
  wet *= uWet; if (wet > 0.) { float pool = smoothstep(.45, .6, fbm(p * .33 + 9., 3)) * wet; a *= 1. - .4 * wet; rough = mix(mix(rough, .35, wet), .06, pool); }
  oC = vec4(finish(a, normalize(vec3(-b.x, 1., -b.y)), vW, rough, 0., glow, 0., 1.), 1.);
}`];

// Pools of lamplight on the street, laid over it.
export const pool = [HEAD + FRAME + `layout(location=0) in vec4 aPos; layout(location=1) in vec4 aCol; out vec2 q; out vec3 c; void main() { q = vec2(gl_VertexID & 1, gl_VertexID >> 1) * 2. - 1.; c = aCol.rgb / (1. + aPos.y * .5); gl_Position = uVP * vec4(aPos.x + q.x * aPos.w * .8, .06, aPos.z + q.y * aPos.w * .8, 1.); if (aCol.w > 0.) gl_Position = vec4(2.); }`,
HEAD + `in vec2 q; in vec3 c; out vec4 o; void main() { float d = length(q); if (d > 1.) discard; float k = 1. - d; vec3 l = c * k * k * .022; o = vec4(l / (1. + l * .9), 1.); }`];

// Rain, snow, petals and dust: worked out on the graphics chip from nothing but the time.
export const air = [HEAD + FRAME + `uniform vec4 uAt; uniform vec4 uKind; out float vA; flat out vec3 vC2; flat out float vSpin;
float h(float n) { return fract(sin(n) * 43758.5453); }
void main() { float id = float(gl_InstanceID), s = uAt.w; vec3 r = vec3(h(id * 1.37), h(id * 2.71 + 3.), h(id * 3.93 + 7.)), v = uKind.x < .5 ? vec3(uWind * 2., -34., 1.) : uKind.x < 1.5 ? vec3(uWind * 1.6, -3.2, .8) : vec3(uWind * 2.6 + 1., -1.3, 1.1);
  vec3 p = r * s + v * uTime * (.8 + .4 * h(id + .5)); if (uKind.x > .5) p += vec3(sin(uTime * 1.3 + id), .3 * sin(uTime + id * 2.), cos(uTime * 1.1 + id * 1.7)) * 1.2; vec3 c = uAt.xyz - vec3(s * .5, 0., s * .5); p = c + mod(p - c, s) * vec3(1., .55, 1.);
  float e = float(gl_VertexID & 1); if (uKind.x < .5) p -= v * .022 * e; gl_Position = uVP * vec4(p, 1.); gl_PointSize = clamp(uKind.y / gl_Position.w, 1.5, 22.); vA = uKind.z * smoothstep(0., .1, h(id * 9.1)); vSpin = id + uTime * 2.; vC2 = uKind.x < .5 ? vec3(.75, .82, .95) : uKind.x < 1.5 ? vec3(1.) : uKind.w < .5 ? (h(id * 5.) < .5 ? vec3(1., .62, .8) : vec3(1., .85, .92)) : uKind.w < 1.5 ? vec3(.93, .72, .45) : (h(id * 5.) < .5 ? vec3(.95, .55, .15) : vec3(.85, .35, .12)); }`,
HEAD + `in float vA; flat in vec3 vC2; flat in float vSpin; uniform vec4 uKind; out vec4 o; void main() { float a = vA; if (uKind.x > .5) { vec2 q = gl_PointCoord * 2. - 1.; if (uKind.x > 1.5) { float c = cos(vSpin), s = sin(vSpin); q = mat2(c, s, -s, c) * q; q.y *= 1.9; } float d = length(q); if (d > 1.) discard; a *= uKind.x > 1.5 ? 1. : 1. - d * d; } o = vec4(vC2, a); }`];

// Dust, sparks and confetti from what happens in the city.
export const puff = [HEAD + FRAME + `layout(location=0) in vec4 aPos; layout(location=1) in vec4 aCol; uniform float uPx; out vec4 c; void main() { gl_Position = uVP * vec4(aPos.xyz, 1.); gl_PointSize = clamp(aPos.w * uPx / gl_Position.w, 1., 180.); c = aCol; }`,
HEAD + `in vec4 c; out vec4 o; void main() { float d = length(gl_PointCoord * 2. - 1.); if (d > 1.) discard; o = vec4(c.rgb, c.a * (1. - d * d)); }`];
