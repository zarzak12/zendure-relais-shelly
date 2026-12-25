// Page de controle affichee sur http://<adresse de la carte>/. Donnees : /etat, /historique et /zendure.
#pragma once
namespace esphome::relais_zendure {
const char PAGE[] = R"HTML(<!doctype html><html lang="fr"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>Relais Zendure</title>
<link rel="icon" href="data:,">
<style>
:root{color-scheme:light;--plan:#f4f5f6;--surf:#fff;--ink:#191919;--ink2:#5d6166;--trait:#dfe2e5;--s1:#257de0;--s2:#f47230;--act:#1b64be;--ok:#006c10;--err:#b82a2b;--errbg:#fdecec}
@media(prefers-color-scheme:dark){:root{color-scheme:dark;--plan:#0b0b0b;--surf:#191919;--ink:#efefef;--ink2:#a3a6aa;--trait:#34373a;--s1:#338ced;--s2:#e76624;--act:#2370cd;--ok:#3fc956;--err:#ff8c8c;--errbg:#3a1a1a}}
*{box-sizing:border-box}body{margin:0;background:var(--plan);color:var(--ink);font:16px/1.45 system-ui,-apple-system,"Segoe UI",sans-serif}
main{max-width:1080px;margin:0 auto;padding:16px;display:grid;gap:16px;grid-template-columns:minmax(0,1fr)}
@media(min-width:900px){main{grid-template-columns:minmax(0,1fr) 340px;padding:28px}.large{grid-column:1/-1}}
.pile{display:grid;gap:16px;align-content:start;min-width:0}
header{display:flex;flex-wrap:wrap;gap:6px 18px;align-items:baseline}h1{font-size:19px;margin:0;margin-right:auto}h2{font-size:16px;margin:0 0 12px}
section{background:var(--surf);border:1px solid var(--trait);border-radius:10px;padding:18px;min-width:0}
.voyant{font-size:14px;color:var(--ink2)}.voyant b{color:var(--ok);font-weight:600}.voyant.ko b{color:var(--err)}
.calcul{display:grid;grid-template-columns:1fr auto auto auto auto;gap:4px 14px;align-items:end;font-variant-numeric:tabular-nums}
.calcul span{color:var(--ink2);font-size:14px;align-self:start}.calcul .op{font-size:26px;color:var(--ink2);line-height:1.2}
.calcul strong{font-size:30px;line-height:1.1;font-weight:600;white-space:nowrap}.calcul #r{font-size:clamp(46px,12vw,72px);letter-spacing:-.03em;line-height:.95}
.calcul small{font-size:.45em;font-weight:500;letter-spacing:0}
.cle{display:inline-block;width:16px;height:3px;border-radius:2px;vertical-align:middle;margin-right:6px}
@media(max-width:899px){.pile{display:contents}#sq,#sd{order:1}}
@media(max-width:560px){.calcul{grid-template-columns:auto auto auto auto;justify-content:start}.calcul span{white-space:nowrap}.calcul .reel{grid-column:1/-1}.calcul .reel+*{margin-top:12px}.calcul strong{font-size:26px}}
#phrase{margin:14px 0 0;color:var(--ink2)}
#graphe,#gz{position:relative;touch-action:pan-y}svg{display:block;width:100%;height:230px;overflow:visible}svg text{fill:var(--ink2);font-size:12px;font-variant-numeric:tabular-nums}
.legende{display:flex;gap:18px;font-size:14px;color:var(--ink2);margin:-4px 0 10px;flex-wrap:wrap}
.bulle{position:absolute;top:0;pointer-events:none;background:var(--surf);border:1px solid var(--trait);border-radius:8px;padding:8px 10px;font-size:13px;box-shadow:0 4px 14px #0002;white-space:nowrap}
.bulle b{font-variant-numeric:tabular-nums}
#sz{height:270px}.titre{display:flex;justify-content:space-between;align-items:center;gap:12px;margin-bottom:14px}.titre h2{margin:0}.titre .choix{margin:0;min-width:150px}.titre .choix span{padding:7px 10px}
.trois{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:12px;margin-bottom:16px;font-variant-numeric:tabular-nums}.trois span,.trois small{display:block;font-size:14px;color:var(--ink2)}.trois strong{font-size:26px;font-weight:600;line-height:1.25}.trois .ko{color:var(--err)}
dl{display:grid;grid-template-columns:auto 1fr;gap:7px 16px;margin:0;font-size:15px}dt{color:var(--ink2)}dd{margin:0;text-align:right;font-variant-numeric:tabular-nums}
label,legend{font-size:14px;color:var(--ink2);padding:0}fieldset{border:0;margin:0 0 14px;padding:0;min-width:0}
.choix{display:grid;grid-auto-flow:column;grid-auto-columns:1fr;gap:6px;margin-top:6px}.choix input{position:absolute;opacity:0}
.choix span{display:block;text-align:center;padding:10px 4px;border:1px solid var(--trait);border-radius:8px;color:var(--ink);font-size:15px;cursor:pointer}
.choix input:checked+span{border-color:var(--act);box-shadow:inset 0 0 0 1px var(--act);font-weight:600}
input:focus-visible+span,button:focus-visible,summary:focus-visible,input:focus-visible,select:focus-visible{outline:3px solid var(--s1);outline-offset:2px}
button,select,input[type=password]{font:inherit;min-height:44px;border-radius:8px;border:1px solid var(--trait);background:var(--surf);color:var(--ink);padding:8px 14px;width:100%}
select{margin-top:6px}button{cursor:pointer;font-weight:600}button.fort{background:var(--act);border-color:var(--act);color:#fff}button:disabled{opacity:.5;cursor:default}
.note{font-size:14px;color:var(--ink2);margin:10px 0 0}.rangee{display:flex;gap:8px;margin-top:8px}.rangee button{width:auto;flex:1}
#avis{position:fixed;left:50%;bottom:18px;transform:translateX(-50%);width:max-content;max-width:calc(100% - 32px);margin:0;padding:12px 18px;border-radius:10px;background:var(--ink);color:var(--surf);font-size:15px;z-index:2}#avis:empty{display:none}#sec{border:2px solid var(--s2);font-weight:600}#avis.ko{background:var(--errbg);color:var(--err);border:1px solid var(--err)}
#panne{background:var(--errbg);color:var(--err);border-color:var(--err);font-weight:600}[hidden]{display:none!important}
summary{cursor:pointer;color:var(--ink2);font-size:14px;padding:4px 0}.defile{overflow:auto;max-height:260px}table{border-collapse:collapse;width:100%;font-size:14px;font-variant-numeric:tabular-nums}td,th{text-align:right;padding:4px 8px;border-bottom:1px solid var(--trait)}td:first-child,th:first-child{text-align:left;white-space:nowrap}
pre{font-size:12px;overflow:auto;max-height:260px;margin:8px 0 0}
</style></head><body><main>
<header class="large"><h1>Relais Zendure</h1><span class="voyant" id="vs"></span><span class="voyant" id="vr"></span><span class="voyant" id="vz"></span></header>
<section class="large" id="panne" role="alert" hidden></section>
<section class="large" id="sec" role="status" hidden></section>
<div class="pile">
<section aria-label="Puissance du réseau">
<div class="calcul"><div class="reel"><span><i class="cle" style="background:var(--s1)"></i>Réseau, mesure réelle</span><br><strong id="r">–</strong></div><div class="op" id="signe">−</div><div><span>Décalage</span><br><strong id="d">–</strong></div><div class="op">=</div><div><span><i class="cle" style="background:var(--s2)"></i>Vu par Zendure</span><br><strong id="t">–</strong></div></div>
<p id="phrase"></p></section>
<section><h2>10 dernières minutes</h2><div class="legende"><span><i class="cle" style="background:var(--s1)"></i>Mesure réelle</span><span><i class="cle" style="background:var(--s2)"></i>Vu par Zendure</span></div>
<div id="graphe"><svg id="svg" role="img" aria-label="Puissance du réseau sur 10 minutes, détail dans le tableau"></svg><div id="bulle" class="bulle" hidden></div></div>
<details><summary>Voir les valeurs</summary><div class="defile"><table><thead><tr><th>Il y a</th><th>Réelle (W)</th><th>Vue par Zendure (W)</th></tr></thead><tbody id="tab"></tbody></table></div></details></section>
<section id="sq"><div class="titre"><h2>Réponses à Zendure</h2><div class="choix" role="radiogroup" aria-label="Période"><label><input type="radio" name="hz" value="1" checked><span>1 h</span></label><label><input type="radio" name="hz" value="24"><span>24 h</span></label></div></div>
<div class="trois"><div><span>Requêtes</span><strong id="zn">–</strong><small id="zn2"></small></div><div><span>Temps de réponse</span><strong id="zt">–</strong><small id="zt2"></small></div><div><span>Échecs</span><strong id="ze">–</strong><small id="ze2"></small></div></div>
<div class="legende"><span><i class="cle" style="background:var(--s1)"></i>Moyenne</span><span><i class="cle" style="background:var(--s2)"></i>La plus lente</span><span><i class="cle" style="background:var(--err)"></i>Échecs</span></div>
<div id="gz"><svg id="sz" role="img" aria-label="Temps de réponse et nombre de requêtes de Zendure, détail dans le tableau"></svg><div id="bz" class="bulle" hidden></div></div>
<p class="note" id="nz"></p>
<details><summary>Voir les valeurs</summary><div class="defile"><table><thead><tr><th>Il y a</th><th>Requêtes</th><th>Moyenne (ms)</th><th>La plus lente (ms)</th><th>Échecs</th></tr></thead><tbody id="tz"></tbody></table></div></details></section>
<section id="sd"><h2>Détails</h2><dl id="infos"></dl><details style="margin-top:12px" id="dj"><summary>Journal des connexions</summary><pre id="jr"></pre></details></section>
</div>
<div class="pile">
<section><h2>Charge depuis le réseau</h2><div id="encours" hidden><p id="ec" style="margin:0 0 12px"></p><button id="stop">Arrêter la charge</button></div>
<div id="lancer"><fieldset><legend>Puissance de la batterie, hors maison</legend><div class="choix" id="pw"><label><input type="radio" name="w" value="1000"><span>1000 W</span></label><label><input type="radio" name="w" value="1500"><span>1500 W</span></label><label><input type="radio" name="w" value="2000" checked><span>2000 W</span></label></div></fieldset>
<fieldset><label for="du">Durée</label><select id="du"><option value="3">3 minutes (essai)</option><option value="30">30 minutes</option><option value="60" selected>1 heure</option><option value="120">2 heures</option><option value="240">4 heures</option><option value="480">8 heures</option></select></fieldset>
<fieldset><label for="so">Niveau à atteindre</label><select id="so"><option>50</option><option>80</option><option>95</option><option selected>100</option></select></fieldset>
<button class="fort" id="go">Lancer la charge</button></div><p class="note">Si la maison approche 9 000 W au total, la charge baisse d’elle-même. Une fois le niveau atteint, la batterie garde son énergie jusqu’à la fin.</p></section>
<section><h2>Relais Shelly</h2><p id="re" style="margin:0 0 12px"></p><button id="perm">Garder en permanence</button><div class="rangee"><button id="quinze">Activer 15 min</button><button id="arret">Arrêter</button></div></section>
<section><h2>Accès</h2><form id="fc"><label for="cle">Clé de commande</label><input type="password" id="cle" autocomplete="current-password" style="margin-top:6px"><div class="rangee"><button>Enregistrer</button><button type="button" id="oubli">Oublier</button></div></form><p class="note" id="nc"></p><button id="reb" style="margin-top:12px">Redémarrer la carte</button></section>
</div></main><p id="avis" role="status"></p>
<script>
const $=i=>document.getElementById(i),nf=new Intl.NumberFormat('fr-FR'),W=v=>nf.format(Math.round(v)).replace('-','−');
let E=null,H=null,rates=0;
function mettre(e,v){e.textContent=v;const s=document.createElement('small');s.textContent=' W';e.append(s)}
function duree(s){s=Math.max(0,Math.round(s));const j=Math.floor(s/86400),h=Math.floor(s%86400/3600),m=Math.floor(s%3600/60);return j?j+' j '+h+' h':h?h+' h '+String(m).padStart(2,'0'):m?m+' min '+String(s%60).padStart(2,'0'):s+' s'}
function voyant(e,ok,nom,txt){e.className='voyant'+(ok?'':' ko');e.textContent=nom+' ';const b=document.createElement('b');b.textContent=(ok?'✓ ':'✕ ')+txt;e.append(b)}
function cle(){try{return localStorage.getItem('cle')||''}catch(e){return ''}}
let td=0;function dire(t,ko){$('avis').textContent=t;$('avis').className=ko?'ko':'';clearTimeout(td);td=setTimeout(()=>$('avis').textContent='',ko?9000:6000)}
function peindre(){const e=E,ok=e.frais,z=e.nbZ>0&&e.zDer<20;
voyant($('vs'),ok,'Shelly',ok?'mesure en direct':'ne répond plus');voyant($('vr'),e.actif,'Relais',e.actif?(e.permanent?'permanent':'actif'):'arrêté');voyant($('vz'),z,'Zendure',z?'lit toutes les '+nf.format(e.zMoy)+' s':'ne lit pas');
if(ok){mettre($('r'),W(e.reel));mettre($('d'),W(Math.abs(e.dec)));mettre($('t'),W(e.reel+e.dec))}else for(const i of 'rdt')$(i).textContent='–';
$('phrase').textContent=!ok?'La carte refuse de répondre à Zendure tant que la mesure manque.':(Math.abs(e.reel)<50?'La maison est à l’équilibre avec le réseau.':e.reel>0?'La maison prend '+W(e.reel)+' W au réseau.':'La maison renvoie '+W(-e.reel)+' W au réseau.');
$('sec').hidden=!e.secours;if(e.secours)$('sec').textContent='Réseau coupé depuis '+duree(e.secDepuis)+'. La maison fonctionne sur la batterie'+(e.batOk?', à '+e.soc+' %.':'.');if(ok&&e.secours)$('phrase').textContent='Aucun courant ne vient du réseau.';
const c=e.chg||e.manuel;$('encours').hidden=!c;$('lancer').hidden=c;if(c)$('ec').textContent=e.chg?(e.secours?'Charge en pause pendant la coupure. Elle reprendra au retour du réseau. Fin dans '+duree(e.chgReste)+' au plus tard.':!e.batOk?'Charge en attente : la batterie ne répond pas à la carte.':e.chgFin?'Niveau atteint ('+e.soc+' %). La batterie garde son énergie encore '+duree(e.chgReste)+'.':'La batterie charge à '+W(e.bat)+' W pour '+W(e.chgW)+' W demandés'+(e.chgBride?', limitée par les '+W(e.chgMax)+' W de la maison':'')+'. Batterie à '+e.soc+' %, objectif '+e.chgSoc+' %. Fin dans '+duree(e.chgReste)+' au plus tard.'):'En cours : décalage de '+W(-e.dec)+' W. Fin dans '+duree(e.decReste)+'.';
$('re').textContent=e.actif?(e.permanent?'Actif en permanence, même après une coupure de courant.':'Actif encore '+duree(e.relReste)+', puis arrêt.'):(e.permanent?'Permanent, mais inactif : '+e.relais+'.':(e.relais.startsWith('refus')?'Relais '+e.relais+'.':'Inactif. Zendure ne voit pas ce compteur.'));
$('perm').hidden=e.permanent;$('perm').className='fort';$('quinze').hidden=e.actif;
const L=[['Batterie',e.batOk?e.soc+' %, '+(e.bat>0?'charge '+W(e.bat)+' W':e.bat<0?'décharge '+W(-e.bat)+' W':'au repos'):'ne répond pas'],['Adresse',e.ip],['Énergie prise au réseau',nf.format(e.imp)+' kWh'],['Énergie renvoyée',nf.format(e.exp)+' kWh'],['Tension',nf.format(e.u)+' V'],['Lectures de Zendure',nf.format(e.nbZ)],['Dernière lecture',e.nbZ?'il y a '+duree(e.zDer):'aucune'],['Plus long écart récent',e.nbZ>1?nf.format(e.zMax)+' s':'–'],['Signal Wi-Fi',W(e.rssi)+' dBm'],['En marche depuis',duree(e.marche)],['Mémoire libre',e.mem+' Ko']];
$('infos').replaceChildren(...L.flatMap(([a,b])=>{const t=document.createElement('dt'),d=document.createElement('dd');t.textContent=a;d.textContent=b;return[t,d]}))}
function pas(m){const p=10**Math.floor(Math.log10(m));return[1,2,5,10].map(k=>k*p).find(k=>k>=m)}
let G=null;
function tracer(){if(!H)return;const s=$('svg'),w=s.clientWidth,h=230,g=52,b=22,n=H.max,o=n-H.r.length,v=[...H.r,...H.t].filter(x=>x!=null);if(!v.length||!w)return;
let lo=Math.min(0,...v),hi=Math.max(0,...v);if(hi-lo<400){hi=Math.max(hi,200);lo=Math.min(lo,-200)}const p=pas((hi-lo)/4);lo=Math.floor(lo/p)*p;hi=Math.ceil(hi/p)*p;
const X=i=>g+(i+o)/(n-1)*(w-g-6),Y=y=>8+(hi-y)/(hi-lo)*(h-b-8);let q='';
for(let y=lo;y<=hi+1e-6;y+=p)q+=`<line x1="${g}" x2="${w-6}" y1="${Y(y)}" y2="${Y(y)}" stroke="var(${y?'--trait':'--ink2'})"/><text x="${g-8}" y="${Y(y)+4}" text-anchor="end">${W(y)}</text>`;
for(const m of[10,5,0]){const x=g+(1-m*60/(H.pas*n))*(w-g-6);q+=`<text x="${x}" y="${h-3}" text-anchor="${m==10?'start':m?'middle':'end'}">${m?'−'+m+' min':'maintenant'}</text>`}
const ch=a=>{let c='',u=1;a.forEach((y,i)=>{if(y==null){u=1;return}c+=(u?'M':'L')+X(i).toFixed(1)+' '+Y(y).toFixed(1);u=0});return c};
q+=`<path d="${ch(H.t)}" fill="none" stroke="var(--s2)" stroke-width="2" stroke-linejoin="round"/><path d="${ch(H.r)}" fill="none" stroke="var(--s1)" stroke-width="2" stroke-linejoin="round"/><line id="cur" y1="8" y2="${h-b}" stroke="var(--ink2)" visibility="hidden"/>`;s.setAttribute('viewBox',`0 0 ${w} ${h}`);s.innerHTML=q;G={g,w,n,o,X};
if($('tab').closest('details').open)tableau()}
function tableau(){const k=Math.round(30/H.pas),l=[];for(let i=H.r.length-1;i>=0;i-=k){const tr=document.createElement('tr');for(const x of[duree((H.r.length-1-i)*H.pas),H.r[i]==null?'–':W(H.r[i]),H.t[i]==null?'–':W(H.t[i])]){const c=document.createElement('td');c.textContent=x;tr.append(c)}l.push(tr)}$('tab').replaceChildren(...l)}
$('tab').closest('details').addEventListener('toggle',()=>H&&tableau());
$('graphe').addEventListener('pointermove',ev=>{if(!G)return;const x=ev.clientX-$('graphe').getBoundingClientRect().left,i=Math.max(0,Math.min(H.r.length-1,Math.round((x-G.g)/(G.w-G.g-6)*(G.n-1)-G.o))),c=$('cur'),u=$('bulle');c.setAttribute('x1',G.X(i));c.setAttribute('x2',G.X(i));c.setAttribute('visibility','visible');
const lg=[['','il y a '+duree((H.r.length-1-i)*H.pas)],['--s1',H.r[i],'réelle'],['--s2',H.t[i],'vue par Zendure']];u.replaceChildren(...lg.map(([k,a,n])=>{const d=document.createElement('div');if(!k){d.textContent=a;return d}const t=document.createElement('i');t.className='cle';t.style.background='var('+k+')';const b=document.createElement('b');b.textContent=a==null?'–':W(a)+' W';d.append(t,b,' '+n);return d}));u.hidden=false;u.style.left=Math.max(0,Math.min(G.w-u.offsetWidth,G.X(i)>G.w/2?G.X(i)-u.offsetWidth-12:G.X(i)+12))+'px'});
$('graphe').addEventListener('pointerleave',()=>{$('bulle').hidden=true;$('cur')&&$('cur').setAttribute('visibility','hidden')});
let Z=null,K=null;const pct=(a,n)=>{const p=100*a/n;return a&&p<.01?'< 0,01 %':nf2.format(p)+' %'},nf2=new Intl.NumberFormat('fr-FR',{maximumFractionDigits:2}),nf1=new Intl.NumberFormat('fr-FR',{maximumFractionDigits:1});
const minutesZ=i=>i?Z.pas:Z.premier,agoZ=i=>{let m=1;for(let k=Z.nb.length-1;k>i;k--)m+=minutesZ(k);return m<60?m+' min':Math.floor(m/60)+' h '+String(m%60).padStart(2,'0')};
function tracerZ(){if(!Z)return;const N=Z.nb.length,tot=Z.nb.reduce((a,b)=>a+b,0),ech=Z.ech.reduce((a,b)=>a+b,0),min=N?Z.premier+(N-1)*Z.pas:0;
$('zn').textContent=N?nf.format(tot):'–';$('zn2').textContent=N?nf1.format(tot/min)+' par minute':'';
$('zt').textContent=tot?nf.format(Math.round(Z.nb.reduce((a,b,i)=>a+b*(Z.moy[i]||0),0)/tot))+' ms':'–';$('zt2').textContent=tot?'au pire '+nf.format(Math.max(...Z.pire))+' ms':'';
$('ze').textContent=tot?pct(ech,tot):'–';$('ze').className=ech?'ko':'';$('ze2').textContent=tot?nf.format(ech)+' sur '+nf.format(tot):'';
const s=$('sz'),w=s.clientWidth,g=52,D=6,h1=164,b0=194,b1=248,n=Z.max,o=n-N,p1=(w-g-D)/n,X=i=>g+(i+o+.5)*p1;if(!w)return;
const v=Z.pire.filter(x=>x!=null),p=pas(Math.max(100,...v)/3),hi=Math.ceil(Math.max(100,...v)/p)*p,Y=y=>26+(hi-y)/hi*(h1-26),pm=Z.nb.map((x,i)=>x/minutesZ(i)),q2=pas(Math.max(12,...pm)/2),hb=Math.ceil(Math.max(12,...pm)/q2)*q2,B=y=>b1-y/hb*(b1-b0);let q=`<text x="0" y="9">Temps de réponse (ms)</text><text x="0" y="${b0-13}">Requêtes par minute</text>`;
const tr=(y,t,z)=>`<line x1="${g}" x2="${w-D}" y1="${y}" y2="${y}" stroke="var(${z?'--ink2':'--trait'})"/><text x="${g-8}" y="${y+4}" text-anchor="end">${t}</text>`;
for(let y=0;y<=hi+1e-6;y+=p)q+=tr(Y(y),nf.format(y),!y);q+=tr(B(hb),nf.format(hb))+tr(b1,'0',1);
const H1=Z.pas*Z.max;for(const m of[H1,H1/2,0])q+=`<text x="${g+(1-m/H1)*(w-g-D)}" y="266" text-anchor="${m==H1?'start':m?'middle':'end'}">${m?'−'+(m<120?m+' min':m/60+' h'):'maintenant'}</text>`;
const lb=Math.max(1,p1-(p1>5?2:.5));pm.forEach((x,i)=>{if(!x)return;const e=Z.ech[i]?Math.max(3,(b1-B(x))*Z.ech[i]/Z.nb[i]):0,t=B(x),x0=X(i)-lb/2;q+=`<rect x="${x0}" y="${Math.min(b1,t+e)}" width="${lb}" height="${Math.max(0,b1-t-e)}" fill="var(--s1)"/>`;if(e)q+=`<rect x="${x0}" y="${t}" width="${lb}" height="${e}" fill="var(--err)"/>`});
const ch=a=>{let c='',u=1;a.forEach((y,i)=>{if(y==null){u=1;return}c+=(u?'M':'L')+X(i).toFixed(1)+' '+Y(y).toFixed(1)+(u?'l0 0':'');u=0});return c};
for(const[a,k]of[[Z.pire,'--s2'],[Z.moy,'--s1']])q+=`<path d="${ch(a)}" fill="none" stroke="var(${k})" stroke-width="2" stroke-linejoin="round" stroke-linecap="round"/>`;
q+=`<line id="cz" y1="26" y2="${b1}" stroke="var(--ink2)" visibility="hidden"/>`;s.setAttribute('viewBox',`0 0 ${w} 270`);s.innerHTML=q;K={g,w,n,o,X,p1};noteZ();if($('tz').closest('details').open)tableauZ()}
function noteZ(){if(!Z||!E)return;$('nz').textContent=(!Z.nb.length?'La courbe commence une minute après le démarrage de la carte. ':!Z.nb.some(x=>x)?'Zendure n’a rien demandé pendant cette période. ':'')+(E.zEch?'Depuis le démarrage : '+nf.format(E.zEch)+(E.zEch>1?' échecs':' échec')+' sur '+nf.format(E.nbZ)+' requêtes ('+pct(E.zEch,E.nbZ)+'). Dernier il y a '+duree(E.zEchDer)+' : '+E.zEchQuoi+'.':E.nbZ?'Aucun échec sur '+nf.format(E.nbZ)+' requêtes depuis le démarrage.':'')}
function tableauZ(){const l=[];for(let i=Z.nb.length-1;i>=0;i--){const tr=document.createElement('tr');for(const x of[agoZ(i),nf.format(Z.nb[i]),Z.moy[i]==null?'–':nf.format(Z.moy[i]),Z.pire[i]==null?'–':nf.format(Z.pire[i]),nf.format(Z.ech[i])]){const c=document.createElement('td');c.textContent=x;tr.append(c)}l.push(tr)}$('tz').replaceChildren(...l)}
$('tz').closest('details').addEventListener('toggle',()=>Z&&tableauZ());
$('gz').addEventListener('pointermove',ev=>{if(!K||!Z.nb.length)return;const x=ev.clientX-$('gz').getBoundingClientRect().left,i=Math.max(0,Math.min(Z.nb.length-1,Math.floor((x-K.g)/K.p1)-K.o)),c=$('cz'),u=$('bz');c.setAttribute('x1',K.X(i));c.setAttribute('x2',K.X(i));c.setAttribute('visibility','visible');
const ms=y=>y==null?'–':nf.format(y)+' ms';u.replaceChildren(...[['','il y a '+agoZ(i)],['--s1',ms(Z.moy[i]),'en moyenne'],['--s2',ms(Z.pire[i]),'au pire'],['--ink2',nf.format(Z.nb[i]),(Z.nb[i]>1?'requêtes':'requête')+(minutesZ(i)>1?' en '+minutesZ(i)+' min':'')],['--err',nf.format(Z.ech[i]),Z.ech[i]>1?'échecs':'échec']].map(([k,a,t])=>{const d=document.createElement('div');if(!k){d.textContent=a;return d}const y=document.createElement('i');y.className='cle';y.style.background='var('+k+')';const b=document.createElement('b');b.textContent=a;d.append(y,b,' '+t);return d}));u.hidden=false;u.style.left=Math.max(0,Math.min(K.w-u.offsetWidth,K.X(i)>K.w/2?K.X(i)-u.offsetWidth-12:K.X(i)+12))+'px'});
$('gz').addEventListener('pointerleave',()=>{$('bz').hidden=true;$('cz')&&$('cz').setAttribute('visibility','hidden')});
async function zen(){try{const h=document.querySelector('[name=hz]:checked').value,d=await(await lire('/zendure?h='+h)).json();if(h==document.querySelector('[name=hz]:checked').value){Z=d;$('bz').hidden=true;tracerZ()}}catch(e){}}
for(const e of document.querySelectorAll('[name=hz]'))e.onchange=zen;
async function lire(p){const r=await fetch(p,{cache:'no-store',signal:AbortSignal.timeout(5000)});if(!r.ok)throw 0;return r}
async function tour(){try{E=await(await lire('/etat')).json();rates=0;$('panne').hidden=true;peindre();noteZ();if(H&&E.frais){const a=H.r.length;H.r.push(E.reel);H.t.push(E.reel+E.dec);if(a>=H.max){H.r.shift();H.t.shift()}tracer()}}catch(e){if(++rates>2){$('panne').hidden=false;$('panne').textContent='La carte ne répond plus. Les valeurs affichées sont anciennes.'}}}
async function histo(){try{H=await(await lire('/historique')).json();tracer()}catch(e){}}
async function agir(p,b,fin){if(!cle()){dire('Enregistre d’abord la clé de commande.',1);$('cle').focus();return}b.disabled=true;try{const r=await fetch(p,{method:'POST',headers:{'X-Cle':cle()},signal:AbortSignal.timeout(6000)});const t=await r.text();if(r.status==403)dire('Clé refusée. Vérifie-la puis enregistre-la de nouveau.',1);else if(!r.ok)dire(t,1);else{dire(fin||t);await tour()}}catch(e){dire('La carte n’a pas répondu. Vérifie l’état avant de recommencer.',1)}b.disabled=false}
$('go').onclick=e=>agir('/charge?w='+document.querySelector('[name=w]:checked').value+'&max=9000&soc='+$('so').value+'&min='+$('du').value,e.target,'Charge lancée.');
$('stop').onclick=e=>agir('/charge?stop=1',e.target,'Charge arrêtée.');
function versRelais(b,p){if(!E)return;agir(p,b,'Relais demandé. La page passe sur http://'+E.relIp+' dans quelques secondes.').then(()=>{if(E&&!E.actif&&!$('avis').classList.contains('ko'))setTimeout(()=>{if(!E.relais.startsWith('refus'))location.href='http://'+E.relIp+'/'},12000)})}
$('perm').onclick=e=>E&&E.actif?agir('/relais?permanent=1',e.target,'Relais permanent.'):versRelais(e.target,'/relais?permanent=1');$('quinze').onclick=e=>versRelais(e.target,'/relais');
$('arret').onclick=e=>{if(confirm('Arrêter le relais ? Zendure n’aura plus de compteur, et la carte changera d’adresse.'))agir('/relais?stop=1',e.target,'Relais arrêté. La carte redémarre et reprend l’adresse donnée par la box.')};
$('reb').onclick=e=>{if(confirm('Redémarrer la carte ? Une charge en cours reprendra ensuite'+(E&&!E.permanent?', mais le relais s’arrêtera.':'.')))agir('/redemarrer',e.target,'Redémarrage en cours.')};
function noteCle(){$('nc').textContent=cle()?'Clé enregistrée dans ce navigateur.':'Demandée pour les commandes. Elle reste dans ce navigateur.'}
$('fc').onsubmit=e=>{e.preventDefault();if(!$('cle').value)return;try{localStorage.setItem('cle',$('cle').value);dire('Clé enregistrée.')}catch(x){dire('Ce navigateur refuse d’enregistrer la clé.',1)}$('cle').value='';noteCle()};
$('oubli').onclick=()=>{try{localStorage.removeItem('cle')}catch(x){}dire('Clé oubliée.');noteCle()};
$('dj').addEventListener('toggle',async()=>{if($('dj').open)try{$('jr').textContent=(await(await lire('/journal')).text()).split('\n').slice(1).reverse().join('\n').trim()||'Aucune connexion notée.'}catch(e){$('jr').textContent='Journal indisponible.'}});
addEventListener('resize',()=>{$('bulle').hidden=$('bz').hidden=true;tracer();tracerZ()});noteCle();histo();zen();tour();setInterval(()=>{if(!document.hidden)tour()},2000);document.addEventListener('visibilitychange',()=>{if(!document.hidden){histo();zen();tour()}});setInterval(()=>{if(!document.hidden){histo();zen()}},60000);
</script></body></html>)HTML";
}  // namespace esphome::relais_zendure
