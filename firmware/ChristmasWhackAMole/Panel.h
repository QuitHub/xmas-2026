#pragma once

// Self-contained companion page, served directly from flash. No internet needed.
static const char PANEL[] PROGMEM = R"XMASHTML(<!doctype html>
<html lang="en-GB">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#101b35">
<title>Wild Rally 2 | Christmas Whack-a-Mole</title>
<style>
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
:root{color-scheme:dark;--ink:#ffefd2;--mint:#92e5b4;--dim:#b5d0c1;--deep:#082521;--fir:#123831;--line:#396359;--sun:#ffcd70;--coral:#ff9978}
body{margin:0;padding:0 16px max(24px,env(safe-area-inset-bottom));color:var(--ink);background:radial-gradient(ellipse at 45% 0,#235348,transparent 75%) fixed,#091f20;font:550 15px/1.4 "Trebuchet MS",system-ui,sans-serif;font-variant-numeric:tabular-nums}
button,select{min-height:46px;font:inherit;color:inherit;cursor:pointer;touch-action:manipulation;border:1px solid var(--line);background:var(--fir);border-radius:14px;padding:4px 9px;font-weight:750}
button:active:not(:disabled){transform:translateY(2px)}
:focus-visible{outline:3px solid white;outline-offset:2px}
:disabled{cursor:default;opacity:.54}
[hidden]{display:none!important}
main{max-width:460px;margin:auto}
header,nav,.row{display:flex;align-items:center;gap:9px}
header{padding:20px 0 14px;justify-content:space-between}
h1,h2,h3{margin:0;font:bold 32px/1 Georgia,serif;letter-spacing:-.05em}
h1{display:flex;align-items:center;font-size:clamp(27px,8.5vw,38px);text-shadow:0 3px #2c291c}
h1 svg{width:37px;height:40px;margin-right:7px}
h1 b,h3{color:var(--sun)}
h2{font-size:27px}h3{font-size:21px;letter-spacing:-.025em}
#link{font-size:13px;color:var(--sun)}
#link:before{content:"";display:inline-block;width:7px;height:7px;border-radius:50%;background:currentColor;vertical-align:2px;margin-right:7px}
#link.ok{color:var(--mint)}
nav{background:#071f1dcc;padding:4px;border:1px solid var(--line);border-radius:16px;margin-bottom:16px}
nav button{flex:1;background:none;color:var(--dim);border:0;min-height:42px}
nav button[aria-pressed=true]{background:#28594f;color:var(--ink);box-shadow:inset 0 1px #6c9284}
p{color:var(--dim);margin:7px 0 12px}
small{display:block;font:800 11px/1.4 system-ui;letter-spacing:.1em;text-transform:uppercase;color:var(--dim)}
.cta{display:block;width:100%;min-height:53px;color:#282417;background:var(--sun);border:none;box-shadow:0 4px #ad6535,inset 0 2px #ffebad;font-size:18px}
.danger{background:#692f27;color:#ffdecb;border-color:#d47f60;box-shadow:none}
#hud{display:grid;grid-template-columns:repeat(3,1fr);text-align:center;margin-bottom:14px}
#hud div+div{border-left:1px solid var(--line)}
#hud strong{font:800 28px/1.18 system-ui;color:var(--ink)}
#hud strong.heart{font-size:21px;line-height:33px;color:var(--coral)}
#stage{position:relative;border:5px solid #dba66c;box-shadow:0 4px #87512f,inset 0 6px 10px #07161066;border-radius:21px;background:radial-gradient(ellipse at 50% 45%,#34695b,#153932 76%);overflow:hidden;margin-bottom:16px}
#stage>svg{display:block;width:100%}
.chord{fill:#08231f;stroke:#639382;stroke-width:1}
#map g.active .chord{stroke:var(--sun);stroke-width:2.5}
#map g.active use{display:block}#map g.active>g{display:none}
#map use{display:none}
#help{display:flex;align-items:center;gap:13px;margin:0 0 17px;min-height:74px}
#help p{margin:2px 0 0;font-size:14px}
#pads{display:grid;grid-template-columns:repeat(2,1fr);gap:6px}
#pads b{display:grid;place-items:center;width:29px;height:27px;border-radius:50%;color:var(--dim);background:#123831;border:1px solid var(--line);font-size:14px;box-shadow:0 2px #051f19}
#pads .on{color:var(--deep);background:var(--sun);border-color:var(--sun)}
#levels{display:grid;grid-template-columns:repeat(4,1fr);gap:5px;margin:6px 0 13px}
#levels.paired{grid-template-columns:repeat(3,1fr)}
#levels button{font-size:clamp(12px,3.35vw,15px);padding-inline:1px}
#levels button[aria-pressed=true]{color:var(--sun);border-color:var(--sun);background:#664a2744}
#levels button[aria-pressed=true]:disabled{opacity:1}
#note{background:#562f22;color:#ffe3c8;border-radius:12px;padding:10px 14px;margin-bottom:12px}
@media(max-width:351px){body{padding-inline:10px}h1 svg{width:28px}#link{font-size:12px}}
@media(max-height:730px){header{padding:9px 0}nav{margin-bottom:11px}#hud,#help{margin-bottom:10px}}


#scorecard{position:absolute;inset:0;display:grid;place-content:center;text-align:center}
#scorecard strong{font:bold clamp(40px,15vw,75px)/1.05 Georgia,serif;color:var(--sun);letter-spacing:-.05em}
#scorecard small{color:var(--ink)}
#scorecard b{margin-top:8px}
#foot{display:flex;align-items:center;gap:8px;margin-top:15px}
#foot button{flex:1;font-size:14px}
#setup h2{margin-bottom:7px}
#setup p{font-size:14px}
#setup .row{justify-content:space-between}
#setup .row button{flex:1}
#setup output{font-weight:850;font-size:25px;color:var(--sun);white-space:nowrap}
#stops{display:grid;grid-template-columns:repeat(3,1fr);gap:5px;margin:11px 0}
#stops button{position:relative;display:flex;align-items:center;justify-content:space-between;gap:3px;padding:6px 10px;color:var(--dim)}
#stops b{display:grid;place-items:center;width:24px;height:24px;border-radius:50%;background:#082521;color:var(--sun)}
#stops button:last-child{grid-column:1/-1;justify-content:center;gap:15px}
#stops button:last-child b{background:none;width:auto}
#stops button[aria-pressed=true]{background:var(--sun);color:var(--deep);border-color:var(--sun)}
#stops button[aria-pressed=true] b{color:var(--ink)}
#stops button:last-child[aria-pressed=true] b{color:var(--deep)}
#stops button:disabled{opacity:1;border-color:#2a5147}
#steps{margin:8px 0}
#steps button{background:#28594f;font-size:17px;padding-inline:4px;min-height:51px}
#steps button:active{background:#2c7159}
details{margin:16px 0;border-block:1px solid var(--line)}
summary{padding:12px 0;color:var(--ink);font-weight:bold;cursor:pointer}
select{font-size:16px}label{display:flex;align-items:center;justify-content:space-between;margin-bottom:10px}
#setup small{margin-top:17px}
#safety{color:#ffb196}
#note{position:sticky;top:6px;z-index:4;box-shadow:0 3px 15px #0006}
#network label{display:block;margin-top:13px}
#network input{display:block;width:100%;font:16px/1.4 system-ui;color:var(--ink);margin:5px 0;padding:10px 11px;border-radius:10px;border:1px solid var(--line);background:#071f1d}
#network button{width:100%;margin:8px 0}
#network #saved{color:var(--mint);font-weight:bold}
#network summary{color:var(--mint)}
/* Wild Rally 2. All artwork is inline and works without internet. */
:root{--ink:#fff7dc;--mint:#70f5c6;--dim:#c0cde4;--deep:#111d39;--fir:#233459;--line:#435985;--sun:#ffda50;--coral:#ff7887}
body{background:radial-gradient(ellipse at 55% 0%,#253960 0%,transparent 65%) fixed,#101b35;font-family:ui-rounded,"Trebuchet MS",system-ui,sans-serif;font-weight:550}
main{max-width:455px}
header{padding:17px 0 13px;gap:5px}
h1,h2,h3,#hud strong,#scorecard strong{font-family:ui-rounded,"Arial Rounded MT Bold","Trebuchet MS",system-ui,sans-serif;font-weight:950}
h1{font-style:italic;white-space:nowrap;text-transform:uppercase;font-size:clamp(22px,6.6vw,31px);letter-spacing:-.06em;text-shadow:0 3px #0b1328}
h1 svg{height:auto;width:1.56em;margin-right:.24em;transform:rotate(-9deg)}
h1 em{margin-left:7px;font:900 11px/1 system-ui;letter-spacing:.02em;padding:4px 5px;color:#1a2441;background:var(--sun);border-radius:6px;transform:rotate(-6deg);text-shadow:none}
#link{font-size:12px;font-weight:750}
#link:before{box-shadow:0 0 10px currentColor;margin-right:5px}
nav{background:#0d1833;border-color:#394e73;border-radius:15px;margin-bottom:14px}
nav button[aria-pressed=true]{background:#395589;box-shadow:inset 0 1px #5876a7;border-radius:11px}
nav button{min-height:39px}
#hud{gap:0;background:#162544;border:1px solid #385077;border-radius:18px;padding:10px 0 11px;margin-bottom:13px}
#hud small{font-weight:800;letter-spacing:.11em;font-size:10.5px;display:flex;align-items:center;justify-content:center;gap:5px}
#hud svg{width:15px;height:15px}
#hud strong{display:block;margin-top:2px;letter-spacing:-.035em;font-size:clamp(22px,6.65vw,33px)}
#hud strong#score{color:var(--sun)}
#hud strong#best{color:var(--mint)}
#hud strong.heart{font-size:clamp(18px,5.6vw,25px);color:var(--coral);white-space:nowrap}
#stage{border:2px solid #6d96c6;box-shadow:0 4px #0a142d;background:#192c61;border-radius:22px;margin-bottom:16px}
.chord{fill:#132448;stroke:#87b9de;stroke-width:1.3px}
#map g.active .chord{fill:#523559;stroke-width:3}
#scorecard{place-content:center;place-items:center;gap:3px;padding-bottom:3px;background:radial-gradient(ellipse at 50% 53%,#131d4bbc 4%,#18184266 32%,transparent 64%)}
#scorecard small{font-size:clamp(11px,3.2vw,15px);letter-spacing:.15em;text-shadow:0 2px 3px #111134}
#scorecard strong{color:var(--sun);font-size:clamp(44px,15vw,76px);line-height:1.04;-webkit-text-stroke:1px #ffec92;text-shadow:0 4px #ba551e,0 7px #172046}
#scorecard b{font-size:clamp(12px,3.4vw,15px);font-weight:800;margin-top:5px;color:white;text-shadow:0 2px 3px #121f43}
#stars{display:grid;grid-template-columns:repeat(var(--cols,4),1fr);gap:2px;margin-top:4px;filter:drop-shadow(0 1px 1px #13264c)}
#stars svg{width:clamp(14px,4.2vw,20px);height:auto;color:#9fb6db}
#stars .earned{color:#ffdb58;filter:drop-shadow(0 0 4px #ffcd5980)}
#stars.short svg{width:clamp(21px,6.6vw,29px)}
#stars.short{gap:5px}
#scorecard.perfect small{color:var(--sun)}
#stage .firefly{transform-box:fill-box;transform-origin:center}
@media(prefers-reduced-motion:no-preference){
 .firefly{animation:glow 2.6s ease-in-out infinite alternate}
 .firefly:nth-child(even){animation-delay:-1.4s}
 @keyframes glow{0%{opacity:.55}100%{opacity:1;transform:scale(1.14)}}
 #stars .earned:last-of-type,#stars .new{animation:catch .38s ease-out}
 @keyframes catch{0%{transform:scale(.5) rotate(-24deg)}60%{transform:scale(1.35)}100%{transform:none}}
}
#help{min-height:68px;margin-bottom:15px}
h3{font-size:clamp(17px,5vw,22px);letter-spacing:-.02em}
#help p{font-size:14px;line-height:1.35;color:#d1dcf0;margin-top:5px}
#pads{gap:6px;flex-shrink:0}
#pads b{width:32px;height:32px;background:#1a2848;border:1px solid #6b7fa6;box-shadow:0 2px #0a1430;color:#c6d5ee}
#pads b.on{background:#ffdc51;color:#13203c;border:2px solid #fff0a1;box-shadow:0 2px #cc7816,0 0 11px #ffcd532f}
button{border-radius:12px}
.cta{background:linear-gradient(#ffe978,#ffce39);box-shadow:0 4px #cc751d,inset 0 2px #fff6ab;font-weight:900;color:#152342}
.danger{background:#482a43;color:#ffdfdf;border:1px solid #99516a;box-shadow:none}
#action.danger{background:#ff896b;color:#26152d;border:none;box-shadow:0 4px #ac4248}
#levels{gap:6px;margin-bottom:15px}
#levels button{font-size:clamp(12px,3.3vw,15px);font-weight:750}
#levels button[aria-pressed=true]{color:#1a2642;background:#78edbf;border-color:#adf9e1}
#setup #stops b,#network input{background:#0d1d38}
#stops button[aria-pressed=true] b{color:var(--sun)}
#stops button:last-child[aria-pressed=true] b{background:none;color:var(--deep)}
#steps button{background:var(--fir)}
#network #saved,#network summary{color:var(--mint)}
#note{background:#68293b;color:#ffeae5}
@media(max-width:360px){body{padding-inline:10px}#link{font-size:11px}h1 em{padding:3px;font-size:10px}#help{gap:10px}#help p{font-size:13px}}
@media(max-height:755px){header{padding:8px 0 9px}nav,#hud,#stage,#help{margin-bottom:11px}#hud{padding:6px 0 7px}#help{min-height:60px}}
body,h1,h2,h3,h1 em,small,#hud strong,#scorecard strong{font-family:"Arial Rounded MT Bold","Trebuchet MS",Roboto,"Helvetica Neue",Arial,"Liberation Sans",sans-serif}
#scorecard strong{display:grid;align-items:center;line-height:1;margin-top:3px}
#scorecard b{margin-top:3px}
#onbox{display:flex;align-items:center;justify-content:center;gap:11px;padding:10px 6px;background:#1b2e4f;border:1px dashed #7b9dca;border-radius:15px;color:white;font-size:16px;font-weight:bold}
#onbox b{display:grid;place-items:center;width:38px;height:38px;border-radius:50%;color:#162644;background:#fffefa;border:3px solid #c4d2ea;box-shadow:0 3px #8497b9;font-size:21px}
</style>
</head><body>
<svg aria-hidden="true" width="0" height="0" style="position:absolute">
<defs>
<linearGradient id="sky" x2="0" y2="1"><stop stop-color="#151c55"/><stop offset=".5" stop-color="#4554ac"/><stop offset=".8" stop-color="#9980cf"/><stop offset="1" stop-color="#ffa78d"/></linearGradient>
<linearGradient id="foxcoat" x2="0" y2="1"><stop stop-color="#ffbb49"/><stop offset="1" stop-color="#f46031"/></linearGradient>
<path id="star" d="M12 1.6l3.25 6.65 7.35 1.1-5.3 5.15 1.2 7.3-6.5-3.45-6.5 3.45 1.2-7.3-5.3-5.15 7.35-1.1z" fill="currentColor" stroke="currentColor" stroke-width="1.8" stroke-linejoin="round"/>
<path id="glint" d="M0-6Q1-1 5 0Q1 1 0 6Q-1 1-5 0Q-1-1 0-6" fill="#fff5b6"/>
<path id="fir" d="M0 0l-9 20 4-1-10 16 9-2-13 18 16-3v10h6V48l16 3L7 33l8 2L5 19l4 1Z"/>
<g id="fox">
<path d="M-26-2Q-34-18-31-31Q-28-34-10-20Q0-24 10-20Q29-34 31-31Q34-18 26-2Q28 5 35 7L29 9L33 12Q14 26 0 26Q-14 26-33 12L-29 9L-35 7Q-28 5-26-2Z" fill="url(#foxcoat)" stroke="#192144" stroke-width="2.4" stroke-linejoin="round"/>
<path d="M-23-7L-27-24L-14-15M23-7L27-24L14-15" fill="#9a3942"/>
<path d="M-29 10Q-16-4 0 8Q16-4 29 10Q17 21 0 25Q-17 21-29 10" fill="#fff3d6"/>
<g fill="#192144"><ellipse cx="-12" cy="-2" rx="3.2" ry="4.2"/><ellipse cx="12" cy="-2" rx="3.2" ry="4.2"/><path d="M-4 8Q-5 5 0 5T4 8Q0 14-4 8"/></g>
<path d="M-4 14Q0 18 4 14" fill="none" stroke="#192144" stroke-width="1.8" stroke-linecap="round"/>
<g fill="white"><circle cx="-13" cy="-3" r="1.15"/><circle cx="11" cy="-3" r="1.15"/></g>
<path d="M-22 7l4-1m36 0l4 1" stroke="#ff8c80" stroke-width="3.1" stroke-linecap="round"/>
</g>
<g id="owl">
<path d="M-28 0Q-28-9-30-27Q-19-27-12-20Q0-24 12-20Q19-27 30-27Q28-9 28 0Q30 29 0 31Q-30 29-28 0" fill="#9971e3" stroke="#182144" stroke-width="2.6"/>
<path d="M-19 23Q0 0 19 23Q4 35-19 23" fill="#e9d6ff"/>
<g fill="#fff4ce" stroke="#5c459d" stroke-width="1.3"><circle cx="-12" cy="-1" r="12"/><circle cx="12" cy="-1" r="12"/></g>
<g fill="#182144"><circle cx="-10" cy="-1" r="6.4"/><circle cx="10" cy="-1" r="6.4"/></g>
<g fill="white"><circle cx="-12" cy="-3" r="2"/><circle cx="8" cy="-3" r="2"/></g>
<path d="M-4 7L0 4L4 7L0 13Z" fill="#ffcb43" stroke="#7c4931" stroke-width="1"/>
<path d="M-12 17l3 3 3-3m12 0l3 3 3-3" fill="none" stroke="#835bbd" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"/>
</g>
<g id="frog">
<path d="M-26-8a11 11 0 0 1 20-10h12a11 11 0 0 1 20 10C38 8 21 23 0 23S-38 8-26-8" stroke="#122443" stroke-width="2.5" fill="#81dfa7"/>
<ellipse cy="11" rx="19" ry="10" fill="#d8fca4"/>
<g fill="#1a2740"><circle cx="-15" cy="-12" r="4"/><circle cx="15" cy="-12" r="4"/></g>
<path d="M-9 0Q0 9 9 0" stroke="#1a2740" fill="none" stroke-width="2.6" stroke-linecap="round"/>
</g>
</defs></svg>
<main>
<header>
<h1><svg viewBox="-39 -36 78 68" aria-hidden="true"><use href="#fox"/></svg><span>Wild <b>Rally</b></span><em>v2</em></h1>
<span id="link" role="status">Connecting</span>
</header>
<nav aria-label="Pages"><button id="tabPlay" aria-pressed="true">Play</button><button id="tabSetup" aria-pressed="false">Setup</button></nav>
<div id="note" hidden role="alert"></div>
<section id="play">
<div id="hud"><div><small><svg viewBox="0 0 24 24" color="#ffda50" aria-hidden="true"><use href="#star"/></svg>Score</small><strong id="score">0</strong></div><div><small id="metric">Caught</small><strong id="count">0</strong></div><div><small><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M6 3H18V5H22V8Q22 14 16 14Q15 16 13 16V19H17V22H7V19H11V16Q9 16 8 14Q2 14 2 8V5H6ZM6 7H4Q4 11 7 12ZM18 7H20Q20 11 17 12Z" fill="#70f5c6" fill-rule="evenodd"/></svg>Best</small><strong id="best">0</strong></div></div>
<div id="stage">
<svg viewBox="0 0 360 188" aria-hidden="true">
<path d="M0 0H360V188H0Z" fill="url(#sky)"/>
<circle fill="#fff4bc" opacity=".08" cx="312" cy="34" r="28"/>
<path fill="#ffec9c" d="M313 15a18 18 0 1 0 17 25q-24 5-17-25"/>
<path d="M-15 37Q39-3 92 23T185 25" stroke="#637ded" stroke-width="4" fill="none" opacity=".13"/>
<path fill="#615fa2" d="M0 96L39 68L88 124L121 92L204 153L274 86L293 98L319 71L360 119V188H0Z"/>
<path fill="#b0bbf2" d="M18 83L39 68L60 92L43 84L37 88L32 81ZM307 84L319 71L338 93L320 85L317 90Z"/>
<path fill="#354e87" d="M0 112Q52 67 145 151Q201 169 285 117T360 124V190H0Z"/>
<g fill="#253963"><use href="#fir" transform="translate(308 92)"/><use href="#fir" transform="translate(348 58) scale(1.54)"/><use href="#fir" transform="translate(281 111) scale(.71)"/><use href="#fir" transform="translate(11 46) scale(1.6)"/><use href="#fir" transform="translate(51 95) scale(.79)"/></g>
<path d="M0 129Q58 109 129 142T260 137Q331 117 360 129V189H0Z" fill="#208395"/>
<g fill="#154963"><use href="#fir" transform="translate(66 102) scale(.97)"/><use href="#fir" transform="translate(327 91) scale(1.2)"/><use href="#fir" transform="translate(7 76) scale(1.35)"/></g>
<path d="M0 138Q38 135 96 160Q192 188 253 155Q311 124 360 143V189H0Z" fill="#10374e"/>
<use href="#fox" transform="translate(36 141) rotate(-9) scale(1.05)"/>
<use href="#owl" transform="translate(322 142) rotate(9) scale(1.08)"/>
<path d="M0 157Q30 178 67 164Q111 147 156 179Q219 150 267 167T361 159V190H0Z" fill="#0c283c"/>
<path d="M2 175q24-22 30-1q-19-11-30 1m38-1q21-30 34-15q-21-6-34 15m245-4q8-22 27 0q-19-10-27 0m38 10q14-32 34-18q-17-2-34 18" fill="#248c83"/>
<g fill="#6ff4c5"><circle cx="47" cy="89" r="2.1"/><circle cx="25" cy="97" r="1.5"/><circle cx="73" cy="124" r="2"/><circle cx="297" cy="86" r="1.7"/><circle cx="344" cy="103" r="2"/><circle cx="41" cy="170" r="1.9"/><circle cx="276" cy="149" r="2"/></g>
<g><use class="firefly" href="#glint" x="29" y="28"/><use class="firefly" href="#glint" x="74" y="56"/><use class="firefly" href="#glint" x="202" y="14"/><use class="firefly" href="#glint" x="269" y="39"/><use class="firefly" href="#glint" x="341" y="59"/><use class="firefly" href="#glint" x="285" y="107"/></g>
<g id="map"></g>
</svg>
<div id="scorecard" hidden><small id="round">Round</small><strong id="total"></strong><b id="result">Caught</b><div id="stars" aria-hidden="true"></div></div>
</div>
<div id="help">
<div id="pads" aria-label="Four play buttons"><b>1</b><b>2</b><b>4</b><b>5</b></div>
<div><h3 id="title">Four buttons, nine holes</h3><p id="hint">Try the buttons on the box.</p></div>
</div>
<div id="levels" hidden aria-label="Difficulty"></div>
<div id="onbox" hidden>Press <b>6</b> on the box to play</div>
<button class="cta" id="action" disabled>Connecting…</button>

</section>
<section id="setup" hidden>
<div class="row"><h2 id="calTitle">Servo setup</h2><output id="pulse"></output></div>
<p id="guide"></p>
<p id="safety"></p>
<button id="begin" class="cta" hidden>Request calibration</button>
<details id="network" hidden>
<summary>Play over the internet</summary>
<p id="mode"></p>
<p>Use your home 2.4 GHz Wi-Fi. The password stays on this box. The phone disconnects when you restart.</p>
<label>Network name<input id="ssid" maxlength="32" autocapitalize="none" autocorrect="off" autocomplete="off" spellcheck="false"></label>
<label>Wi-Fi password<input id="password" type="password" maxlength="63" autocomplete="new-password"></label>
<details id="identityPanel"><summary id="keyTitle">Box code</summary>
<p>Each box has its own code. You can save it before handing the box over.</p>
<label>Private box code<input id="code" type="password" autocomplete="new-password" maxlength="28" autocapitalize="characters" spellcheck="false"></label>
</details>
<button id="internet" class="cta">Save settings</button>
<p id="saved" role="status"></p>
<button id="local">Use nearby play instead</button>
<button id="forget">Forget home Wi-Fi</button>
<button class="danger" id="erase">Remove code and Wi-Fi</button>
</details>
<button id="pair" hidden style="width:100%;margin-top:14px">Pair with the other chest</button>
<p id="partner" hidden></p>
<button id="clear" hidden style="width:100%;margin-top:10px">Clear best scores</button>
<div class="row" id="steps" hidden><button data-move="-10">−10</button><button data-move="-5">−5</button><button data-move="5">+5</button><button data-move="10">+10</button></div>
<small id="progress"></small>
<div id="stops"></div>
<button id="mark" class="cta" hidden>Mark window 1</button>
<details id="helpCal">
<summary>How to teach the positions</summary>
<p>Use the printed numbers, reading left to right. Start near hole 9.</p>
<p>Watch the fork as you step. Increasing the pulse may turn either way. Select a hole, line up one face, then mark. For Blank, hide every face.</p>
<p>In one direction around the arc the positions are <b id="order"></b>. Marks must differ by at least 10 µs. Stop before rubbing or buzzing.</p>
<p>Stay connected. Unsaved edits expire after 30 seconds offline or five minutes without an edit. Recheck marks before saving.</p>
</details>
<details id="tune">
<summary>Movement timing</summary>
<label>Travel per 60°<select id="speed"></select></label>
<label>Settling time<select id="settle"></select></label>
<p>Allow time for the face to arrive before the chirp. Increase these if the arm still moves after the cue.</p>
</details>
<div class="row"><button id="cancel" class="danger" hidden>Cancel setup</button><button id="save" class="cta" hidden>Save &amp; lock</button></div>
</section>
<div id="foot"><button id="mute" hidden>Sound on</button><button id="off" class="danger" hidden>Disarm</button></div>
</main>
<script>
'use strict';
const $=id=>document.getElementById(id), show=(id,v)=>$(id).toggleAttribute('hidden',!v);
function label(id,t){const el=$(id);if(el.textContent!==String(t))el.textContent=t}
const modes=['Corners','All nine','Slow','Gentle','Quick','Arcade','Expert','Survival','Head to head'];
const learnTips=['Four corners. One button at a time. Try as often as you like.',
 'Find all nine. Hold one button and add another, or tap them in turn.',
 'Nine turns. You have five seconds for each catch.'];
const names=['Top left','Top middle','Top right','Middle left','Centre','Middle right','Bottom left','Bottom middle','Bottom right','Blank'];
const chords=[1,3,2,5,15,10,4,12,8],order=[6,3,7,4,8,5,0,9,1,2];
let state=null,busy=false,online=false,selected=8,error='',generation=0,timer;
const playPhase=s=>['home','wait','bait','feint','aim','live','hold','back','sync','dance'].includes(s.phase);
function page(setup){
 $('tabPlay').setAttribute('aria-pressed',!setup);
 $('tabSetup').setAttribute('aria-pressed',setup);
 show('play',!setup);show('setup',setup);
}
$('tabSetup').onclick=()=>page(true);
$('tabPlay').onclick=()=>page(false);
// Each hole diagrams a chord. The physical deck has a third column for controls.
$('map').innerHTML=chords.map((mask,i)=>{
 const dots=[1,2,4,8].map((bit,j)=>
 '<circle cx="'+(j%2?6:-6)+'" cy="'+(j<2?-6:6)+'" r="4.5" fill="'+(bit&mask?'#ffdf56':'#485c86')+'"/>').join('');
 return '<g transform="translate('+(111+i%3*69)+' '+(38+Math.floor(i/3)*55)+')"><circle r="24" class="chord"/><g>'+dots+'</g><use href="#'+['owl','frog','fox'][Math.floor(i/3)]+'" transform="scale(.58)"/></g>'
}).join('');
label('order',order.map(i=>i===9?'Blank':i+1).join(' · '));
modes.forEach((text,i)=>{
 const b=document.createElement('button');b.textContent=text;b.onclick=()=>send('level',i);
 $('levels').append(b)
});
names.forEach((name,i)=>{
 const b=document.createElement('button');
 b.innerHTML='<b>'+(i===9?'Blank':i+1)+'</b><span></span>';
 b.onclick=()=>{selected=i;render()};
 $('stops').append(b)
});
for(const id of ['speed','settle']){
 const select=$(id);
 for(let v=id==='speed'?100:20;v<=(id==='speed'?400:300);v+=5)select.add(new Option(v+' ms',v));
 select.onchange=()=>send(id,Number(select.value));
}
document.querySelectorAll('[data-move]').forEach(b=>b.onclick=()=>send('step',Number(b.dataset.move)));
$('action').onclick=()=>{
 if(!state)return;
 if(!state.armed){page(true);return}
 send(playPhase(state)||state.phase==='ready'?'stop':'start')
};
$('off').onclick=()=>send('off');
$('mute').onclick=()=>send('mute',state.muted?0:1);
$('begin').onclick=()=>send('begin');
$('pair').onclick=()=>send('pair');
let clearing=0;
$('clear').onclick=()=>{
 if(Date.now()-clearing<4000){clearing=0;return send('clear')}
 clearing=Date.now();render()
};
$('cancel').onclick=()=>send('cancel');
$('mark').onclick=()=>send('mark',selected);
$('save').onclick=()=>send('save');
async function network(action){
 if(busy||!online||!state||state.phase!=='locked'||document.hidden)return;
 if(['forget','erase'].includes(action)&&!window.confirm(action==='erase'?
    'Remove the private box code and home Wi-Fi? You will need the code to play online again.':
    'Forget this network and switch to nearby play?'))return;
 const body=new URLSearchParams({token:state.token,rev:state.rev,cmd:action,v:0});
 if(action==='save'){
  body.set('ssid',$('ssid').value);body.set('password',$('password').value);
  body.set('key',$('code').value.trim().toUpperCase());
 }
 clearTimeout(timer);
 const id=++generation;
 busy=true;error='';label('saved','Saving…');render();
 try{
  const r=await request('/network',{method:'POST',body});
  if(r.ok){
   $('ssid').value=$('password').value=$('code').value='';
   label('saved','Saved. Switch the box off and on to use these settings.');
  }else label('saved',r.text||'Could not save. Try again.');
 }catch{label('saved','No confirmation. Reconnect to the box and check the saved mode.')}
 await refresh(id)
}
$('internet').onclick=()=>network('save');
for(const action of ['local','forget','erase'])$(action).onclick=()=>network(action);
let badgeKey='';
function badges(showStars,total,hits){
 const key=showStars?total+'-'+hits:'';
 if(badgeKey===key)return;
 badgeKey=key;
 const strip=$('stars');
 strip.classList.toggle('short',total===4);
 strip.setAttribute('style','--cols:'+Math.min(total,9));
 strip.innerHTML=showStars?Array.from({length:total},(_,i)=>
  '<svg viewBox="0 0 24 24" class="'+(i<hits?'earned':'empty')+(i===hits-1?' new':'')+'"><use href="#star"/></svg>').join(''):'';
}
function render(){
 const s=state,disable=!online||busy;
 label('link',online?'Connected':'Offline');
 $('link').classList.toggle('ok',online);
 label('note',online?error:'Lost the box. Rejoin its Wi-Fi. Unplug if it binds.');
 show('note',!online||!!error);
 if(!s)return;
 const p=s.phase, menu=p==='menu', end=p==='end', active=playPhase(s), cal=p==='calibration', confirm=p==='confirm', locked=p==='locked'||p==='pairing', fault=p==='fault', survival=s.level===7, duel=s.level===8, lives=survival||duel, pairing=p==='pairing', ready=p==='ready';
 const total=s.level===0?4:s.level<=2?9:18, help=s.level<2&&p==='live'&&s.target<9;
 const free=s.armed&&(menu||end);
 const preview=menu&&s.target<9, target=preview?s.target:-1;
 const combo=(s.keys&3)|((s.keys>>1)&12);
 label('score',s.score);label('best',s.best);
 label('metric',lives&&active?'Lives':'Caught');
 $('count').classList.toggle('heart',lives&&active);
 label('count',lives&&active?'♥'.repeat(s.life)+'♡'.repeat(3-s.life):s.hits);
 show('map',!active&&!end);show('scorecard',active||end);
 const perfect=end&&!lives&&s.hits===total;
 $('scorecard').classList.toggle('perfect',perfect);
 show('stars',!lives&&(active||end));
 badges(!lives&&(active||end),total,s.hits);
 label('round',end?(duel?(s.won?'You win!':'They win!'):perfect?'All caught!':'Final catch'):modes[s.level]);label('total',s.hits);
 label('result',duel?'caught · they have '+s.theirHits:survival?'caught in '+s.turn+' turns':'caught out of '+total);
 Array.from($('map').children).forEach((g,i)=>g.classList.toggle('active',target===i));
 const padMask=help?chords[s.target]:menu?(combo||chords[target]||0):0;
 Array.from($('pads').children).forEach((pad,i)=>pad.classList.toggle('on',!!(padMask&(1<<i))));
 show('pads',help||(!active&&!end));
 let title,hint,action,guide;
 if(fault){
  title='Servo fault';hint='Unplug the box. Check the mechanism and power before restarting.';action='Power off at the plug'
 }else if(cal||confirm){
  title='Adult setup';hint='Keep fingers clear. Use Setup to finish or cancel.';action='Back to setup'
 }else if(s.practice&&locked){
  title='Ready to practise';
  hint='Try a coloured button. Tap 3 to change level. Tap 6 for '+modes[s.level]+'.';
  action='Open setup'
 }else if(locked){
  title=s.ready?'Wake the box':'First, teach the holes';
  hint=s.ready?'Clear the fork. Hold button 6 for one second to enable play.':'An adult needs to line up the faces before the first round.';
  action='Open setup'
 }else if(ready){
  title='Waiting for the other chest';hint='They need to choose Head to head and tap 6 too.';action='Stop waiting'
 }else if(help){
  title=names[s.target];hint='Press the lit buttons. Take your time. Tap 6 to stop.';action='Stop round'
 }else if(active){
  title='Eyes on the box';hint='Catch the face after the chirp. Tap 6 on the box to stop.';action='Stop round'
 }else{
  title=end?(perfect?'Perfect round!':'Round over'):preview?names[target]:'Try the four coloured buttons';
  hint=end||preview?'':(learnTips[s.level]||'Tap 6 to start a round.');
  action=(end?'Play again · ':'Start · ')+modes[s.level]
 }
 label('title',title);label('hint',hint);label('action',action);
 show('onbox',!!s.practice&&locked);show('action',!s.practice||!locked);
 $('action').disabled=disable||fault;
 $('action').classList.toggle('danger',active||ready);
 show('levels',free);$('levels').classList.toggle('paired',!!s.paired);
 Array.from($('levels').children).forEach((b,i)=>{b.toggleAttribute('hidden',i===8&&!s.paired);b.disabled=disable||!free;b.setAttribute('aria-pressed',s.level===i)});
 show('hint',!!hint);
 show('mute',free);show('off',s.armed);
 $('mute').disabled=$('off').disabled=disable;
 label('mute',s.muted?'GO chirp only':'All sounds');
 $('mute').setAttribute('aria-pressed',!s.muted);
 $('mute').setAttribute('aria-label',s.muted?'Enable feedback sounds':'Mute all except GO');
 label('calTitle',cal?'Line up the fork':confirm?'Confirm at the box':fault?'Servo fault':'Servo setup');
 label('pulse',s.pulse?s.pulse+' µs':'Off');
 if(fault)guide=hint;
 else if(s.practice&&locked)guide='Your positions are saved. Keep the fork clear. Tap 6 on the box to play.';
 else if(locked)guide=s.ready?'Your positions are saved. For play, clear the fork and hold 6 for one second.':'Adult setup · Brace the lid, check the guard and keep hands clear. The servo will centre after confirmation.';
 else if(confirm)guide='Clear the fork. Hold 6 alone on the box for one second within 30 seconds. The arm will move to 1500 µs.';
 else if(cal)guide='Tap once per step (µs). Select a hole below and mark when the face lines up. Selecting never moves the arm.';
 else guide='Disarm before calibration. The motor will release. Use the separate 5 V supply for movement.';
 label('guide',guide);
 label('safety',cal?'Unplug if it binds. Never seek a hard stop. Tap 6 on the box to cancel.':'Unplug if it binds. Use external power with laptop USB disconnected.');
 show('begin',locked);$('begin').disabled=disable;
 label('begin',s.ready?'Adjust calibration':'Request calibration');
 const hasCode=s.identity==='A'||s.identity==='B';
 show('network',!!s.relayAvailable&&p==='locked');
 if(p!=='locked'){$('network').open=false;$('ssid').value=$('password').value=$('code').value=''}
 label('mode',(hasCode?'Box '+s.identity+' · ':'')+(s.remote?'Internet play on next start.':'Nearby play on next start.')+
  (s.home?' Leave both Wi-Fi fields empty to keep the saved network.':''));
 label('keyTitle',hasCode?'Replace the saved code':'Enter the box code');
 if(!hasCode)$('identityPanel').open=true;
 label('internet',s.home?'Save and use internet play':'Save settings');
 show('local',!!s.remote);show('forget',!!s.home);show('erase',hasCode);
 for(const key of ['internet','local','forget','erase'])$(key).disabled=disable||p!=='locked';
 show('pair',locked);$('pair').disabled=disable||pairing;
 label('pair',pairing?'Looking for the other chest…':s.paired?'Pair again':'Pair with the other chest');
 show('partner',locked);
 label('partner',pairing?'On the other chest, hold all four play buttons for two seconds.':s.paired?(s.near?'Paired. The other chest is on.':'Paired. The other chest is off or too far away.'):'Or hold all four play buttons on both chests for two seconds.');
 show('clear',locked);$('clear').disabled=disable;
 label('clear',Date.now()-clearing<4000?'Tap again to clear all best scores':'Clear best scores');
 show('steps',cal);show('helpCal',cal||locked);
 for(const b of $('steps').children){
  b.setAttribute('aria-label',b.textContent+' microseconds');
  const next=s.pulse+Number(b.dataset.move);
  b.disabled=disable||!cal||next<750||next>2250
 }
 const marked=s.stops.filter(Boolean).length;
 label('progress',marked+' / 10 marked · pulse in µs');
 Array.from($('stops').children).forEach((b,i)=>{
  const value=s.stops[i];
  b.disabled=disable||!cal;
  b.setAttribute('aria-pressed',cal&&selected===i);
  b.setAttribute('aria-label',names[i]+(value?' '+value+' microseconds':' unmarked'));
  const t=String(value||'—');if(b.lastChild.textContent!==t)b.lastChild.textContent=t
 });
 show('mark',cal);$('mark').disabled=disable||!cal||!s.pulse;
 label('mark',(s.stops[selected]?'Update ':'Mark ')+(selected===9?'Blank':'hole '+(selected+1)+' · '+names[selected]));
 show('tune',cal);
 for(const id of ['speed','settle']){
  $(id).disabled=disable||!cal;
  if(document.activeElement!==$(id)||disable)$(id).value=s[id];
 }
 show('save',cal);show('cancel',cal||confirm);
 $('save').disabled=disable||marked!==10;
 $('cancel').disabled=disable;
 $('tabPlay').disabled=cal||confirm;
}

async function request(path,options={}){
 const abort=new AbortController();
 const timeout=setTimeout(()=>abort.abort(),3000);
 try{
  const r=await fetch(path,{...options,cache:'no-store',signal:abort.signal});
  return {ok:r.ok,text:await r.text()}
 }finally{clearTimeout(timeout)}
}
async function refresh(id){
 if(id!==generation)return;
 try{
  const r=await request('/state');
  if(id!==generation)return;
  if(!r.ok)throw Error();
  const s=JSON.parse(r.text);
  if(!Array.isArray(s.stops)||s.stops.length!==10||!s.token)throw Error();
  if(['confirm','calibration'].includes(s.phase)){
   page(true);
   if(s.phase==='calibration'&&state?.phase!=='calibration')selected=8;
  }
  if(state?.phase==='calibration'&&s.phase==='locked')$('tune').open=false;
  state=s;online=true
 }catch{if(id===generation)online=false}
 finally{
  if(id===generation){
   busy=false;
   render();
   if(!document.hidden)timer=setTimeout(()=>refresh(id),500)
  }
 }
}
async function send(cmd,v=0){
 if(busy||!online||!state||document.hidden)return;
 clearTimeout(timer);
 const id=++generation;
 busy=true;error='';render();
 try{
  const body=new URLSearchParams({token:state.token,rev:state.rev,cmd,v});
  const r=await request('/cmd',{method:'POST',body});
  if(!r.ok)error=r.text||'Command refused. Check the box.';
  else if(cmd==='save'||cmd==='cancel')page(false);
 }catch{error='No confirmation. Check the box before another tap.'}
 await refresh(id)
}
document.addEventListener('visibilitychange',()=>{
 clearTimeout(timer);
 if(busy)return;
 const id=++generation;
 online=false;
 render();
 if(!document.hidden)refresh(id)
});
refresh(generation);
</script>
</body>
</html>
)XMASHTML";
