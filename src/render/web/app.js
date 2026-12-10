(function(){
  // scroll-reveal: sections rise+fade in as they enter the viewport. Honors
  // reduced-motion (CSS already neutralizes .reveal there; we skip observing).
  var rm=window.matchMedia&&window.matchMedia('(prefers-reduced-motion:reduce)').matches;
  var rev=document.querySelectorAll('.reveal');
  if(rm||!('IntersectionObserver'in window)){rev.forEach(function(e){e.classList.add('in');});}
  else{var io=new IntersectionObserver(function(es){es.forEach(function(en){
    if(en.isIntersecting){en.target.classList.add('in');io.unobserve(en.target);}});},
    {threshold:.12,rootMargin:'0px 0px -8% 0px'});
    rev.forEach(function(e){io.observe(e);});}
  // the page can tell CSS that scripting runs, so a control that needs it
  // (Show more, a facet bar's hiding) only takes effect when it can work
  document.documentElement.classList.add('js');
  // carousels: prev/next scroll the swipe track by ~one viewport (touch/
  // trackpad swipe works natively via overflow scroll + snap).
  /* THE TRACK IS FOUND BY ITS ROLE, NOT BY WHICH BLOCK MADE IT (2026-11-18).
     This looked for `.gallery.carousel` only, so a directory in carousel mode
     (`.cards.directory.carousel`) drew two arrows that did nothing. Any
     `.carousel` inside a `.carousel-wrap` is the track. */
  document.querySelectorAll('.carousel-wrap').forEach(function(w){
    var track=w.querySelector('.carousel');if(!track)return;
    var by=function(){return Math.max(track.clientWidth*0.8,240);};
    var p=w.querySelector('.prev'),n=w.querySelector('.next');
    /* AN ARROW THAT CANNOT MOVE SAYS SO (2026-12-05). Three people on a wide
       screen fit without scrolling, and at either end one arrow has nowhere to
       go; both used to look pressable and do nothing, which reads as broken.
       Now an arrow that cannot move is disabled (and dimmed by the style),
       and both go when the whole row already fits. */
    function state(){var max=track.scrollWidth-track.clientWidth-2;
      if(p)p.disabled=track.scrollLeft<=1;if(n)n.disabled=track.scrollLeft>=max;
      w.classList.toggle('fits',max<=0);}
    if(p)p.addEventListener('click',function(){track.scrollBy({left:-by(),behavior:'smooth'});});
    if(n)n.addEventListener('click',function(){track.scrollBy({left:by(),behavior:'smooth'});});
    track.addEventListener('scroll',function(){state();},{passive:true});
    addEventListener('resize',state);addEventListener('load',state);state();
    // a live directory swaps its cards after load: the row may now scroll
    if('MutationObserver'in window)new MutationObserver(state).observe(track,{childList:true});
  });
  /* click-to-play video. The page ships a poster and a button; the provider's
     iframe is created HERE, on the click, and never before — so a visitor who
     does not press play is not reported to YouTube or Vimeo for having read the
     page. That is the whole point of the block (see render/video.hpp); leaving
     the iframe in the markup would undo it silently.
     `data-embed` is written by the renderer from a parsed provider + id, so it
     is never author-supplied markup. */
  document.querySelectorAll('.videoblk').forEach(function(v){
    var btn=v.querySelector('.vplay');if(!btn)return;
    btn.addEventListener('click',function(){
      var src=v.getAttribute('data-embed');if(!src)return;
      var f=document.createElement('iframe');
      f.setAttribute('src',src);
      f.setAttribute('title',btn.getAttribute('aria-label')||'video');
      f.setAttribute('frameborder','0');
      f.setAttribute('allow','accelerometer;autoplay;encrypted-media;gyroscope;picture-in-picture');
      f.setAttribute('allowfullscreen','');
      f.setAttribute('referrerpolicy','strict-origin-when-cross-origin');
      v.classList.add('playing');
      btn.remove();
      v.appendChild(f);
    });
  });
  // lightbox
  var lb=document.getElementById('lightbox'),img=document.getElementById('lb-img'),
      cap=document.getElementById('lb-cap');
  document.querySelectorAll('.tile').forEach(function(a){
    a.addEventListener('click',function(e){e.preventDefault();
      img.src=a.getAttribute('href');cap.textContent=a.dataset.caption||'';lb.hidden=false;});
  });
  function close(){lb.hidden=true;img.src='';}
  lb.addEventListener('click',function(e){if(e.target===lb||e.target.className==='lb-close')close();});
  document.addEventListener('keydown',function(e){if(e.key==='Escape')close();});
  // live filter: one box per filterable card group
  document.querySelectorAll('.cards.filterable').forEach(function(group){
    var box=document.createElement('div');box.className='filter';
    var input=document.createElement('input');input.placeholder='Filter…';
    box.appendChild(input);group.parentNode.insertBefore(box,group);
    input.addEventListener('input',function(){
      var q=input.value.toLowerCase();
      group.querySelectorAll('.card').forEach(function(c){
        var hay=(c.dataset.tags+' '+c.textContent).toLowerCase();
        c.style.display=hay.indexOf(q)>-1?'':'none';});
    });
  });

  /* ── THE DOWNLOAD FOR YOUR COMPUTER ───────────────────────────────────────
     The author asked for the page to detect the visitor's operating system and
     offer the right build. `src/render/download.hpp` records why this is the
     only shape that request survives in, and the short version is the rule this
     block is built to keep: **it never hides one.**

     A `.wrow.platform-set` is a row the RENDERER decided is a set of per-platform
     downloads -- two or more blocks that named a computer -- and each candidate
     carries `data-platform`. We do exactly two things: move the matching one to
     the front of its row, and label it with the row's own `data-yours` text
     (which is in the page's language, because one app.js serves both).

     Not on a match, not on a miss, not on a browser that tells us nothing does
     anything get removed. With scripting off none of this runs at all and the
     author's order stands, which is the same guarantee the <noscript> rule buys
     everywhere else on the page. */
  var uad=navigator.userAgentData;
  var pstr=((uad&&uad.platform)||navigator.platform||'').toLowerCase();
  var uastr=(navigator.userAgent||'').toLowerCase();
  var fam='';
  /* A phone, a tablet and a Chromebook run none of these installers, and Android
     and Chrome OS both report themselves as Linux -- matching either would badge
     the Linux card "for your computer" on a device that cannot use it. A user
     agent is a guess; when the guess is unsafe the honest move is to say
     nothing and leave the page exactly as it was rendered. */
  if(!/android|iphone|ipad|ipod|cros/.test(pstr+' '+uastr)){
    if(pstr.indexOf('win')===0||pstr.indexOf('windows')>-1)fam='windows';
    else if(pstr.indexOf('mac')>-1)fam='macos';
    else if(pstr.indexOf('linux')>-1)fam='linux';
  }
  if(fam)document.querySelectorAll('.wrow.platform-set').forEach(function(row){
    var label=row.getAttribute('data-yours')||'';
    var cols=row.children,mine=null;
    for(var ci=0;ci<cols.length&&!mine;ci++){
      var a=cols[ci].querySelector('[data-platform]');
      if(!a)continue;
      /* The token is `<family>` or `<family>-<arch>`; only the family is
         matched. A browser will not tell you the architecture it is running on
         -- navigator.platform still says "Win32" on a 64-bit machine -- so the
         arch is carried for the author and the filename, never guessed at. */
      if(((a.getAttribute('data-platform')||'').split('-')[0])===fam)mine=cols[ci];
    }
    if(!mine)return;  // nothing here is for this visitor: leave the row alone
    if(label&&!mine.querySelector('.plat-yours')){
      var b=document.createElement('span');
      b.className='plat-yours';b.textContent=label;
      mine.insertBefore(b,mine.firstChild);
    }
    mine.className+=' is-yours';
    if(row.firstChild!==mine)row.insertBefore(mine,row.firstChild);
  });

  // ── LIVE DIRECTORIES ─────────────────────────────────────────────────────
  // A directory marked `live` refreshes from a small fragment under index/,
  // so updating one contact costs that file being republished rather than the
  // whole site being redeployed. See okf/concepts/platform/data-planes.md.
  //
  // PROGRESSIVE ENHANCEMENT, and every branch below preserves it: the cards
  // are ALREADY in the page, rendered at build time by the same C++ that wrote
  // the fragment. If there is no fetch, if it fails, if it 404s, or if it comes
  // back empty, we leave the page exactly as it was. This can make a directory
  // fresher; it must never make one worse.
  document.querySelectorAll('.cards[data-live]').forEach(function(group){
    var src=group.getAttribute('data-live');
    if(!src||!window.fetch) return;
    fetch(src,{cache:'no-cache'}).then(function(r){
      if(!r.ok) throw 0;
      return r.text();
    }).then(function(html){
      // NEVER blank a directory that has cards. A truncated or empty response
      // is a reason to keep what we have, not to show nothing.
      if(!html||!html.trim()) return;
      group.innerHTML=html;
      // the filter input is a SIBLING inserted above the group, so it survives
      // the swap — but whatever the visitor had typed no longer applies to the
      // new cards, so re-run it
      var box=group.previousElementSibling;
      var input=box&&box.className==='filter'?box.querySelector('input'):null;
      if(input&&input.value) input.dispatchEvent(new Event('input'));
    }).catch(function(){ /* keep the build-time cards */ });
  });

  // ── the marker outline: a port of src/gis/marker.hpp (keep in step). The
  // anchor (0,0) is the location: a pin or balloon stands on its tip. A pin is
  // a head of radius r, 2.2r above the tip, whose sides leave the head along
  // its tangents from the tip and curve in to a sharp point. ──────────────
  function mkOutline(f,r){
    var P=[],PI=Math.PI;
    function arc(cx,cy,rr,a0,a1,n){for(var i=0;i<=n;i++){var a=a0+(a1-a0)*i/n;P.push([cx+rr*Math.cos(a),cy+rr*Math.sin(a)]);}}
    function cub(p0,p1,p2,p3,n,skip){for(var i=skip?1:0;i<=n;i++){var t=i/n,u=1-t;
      P.push([u*u*u*p0[0]+3*u*u*t*p1[0]+3*u*t*t*p2[0]+t*t*t*p3[0],u*u*u*p0[1]+3*u*u*t*p1[1]+3*u*t*t*p2[1]+t*t*t*p3[1]]);}}
    var fx=0,fy=0;
    if(f==='pin'){var h=2.2*r,ph=Math.acos(r/h),C=[0,-h],T=[0,0];
      var Pl=[-r*Math.sin(ph),-h+r*Math.cos(ph)],Pr=[r*Math.sin(ph),-h+r*Math.cos(ph)];
      cub(T,[-0.18*r,-0.5*r],[Pl[0]+(T[0]-Pl[0])*0.45,Pl[1]+(T[1]-Pl[1])*0.45],Pl,6,false);P.pop();
      arc(C[0],C[1],r,PI/2+ph,PI/2-ph+2*PI,24);
      cub(Pr,[Pr[0]+(T[0]-Pr[0])*0.45,Pr[1]+(T[1]-Pr[1])*0.45],[0.18*r,-0.5*r],T,6,true);P.pop();
      fy=-h;}
    else if(f==='balloon'){var a=1.12*r,b=r,tl=0.62*r,tw=0.4*r,cr=0.42*r,top=-tl-2*b,bot=-tl;
      P.push([0,0]);P.push([-tw,bot]);
      arc(-a+cr,bot-cr,cr,PI/2,PI,6);arc(-a+cr,top+cr,cr,PI,1.5*PI,6);
      arc(a-cr,top+cr,cr,1.5*PI,2*PI,6);arc(a-cr,bot-cr,cr,0,PI/2,6);P.push([tw,bot]);fy=bot-b;}
    else if(f==='square'){var q=0.28*r;
      arc(-r+q,-r+q,q,PI,1.5*PI,4);arc(r-q,-r+q,q,1.5*PI,2*PI,4);arc(r-q,r-q,q,0,PI/2,4);arc(-r+q,r-q,q,PI/2,PI,4);}
    else if(f==='diamond'){var d=1.25*r;P=[[0,-d],[d,0],[0,d],[-d,0]];}
    else{arc(0,0,r,-PI/2,1.5*PI,24);P.pop();}
    return {p:P,fx:fx,fy:fy};
  }

  // ── the MAP widget: a hand-rolled READ-ONLY slippy map (canvas tiles +
  // markers). It can pan, zoom, and show names — it can never write. ──────
  document.querySelectorAll('.mapwidget').forEach(function(w){
    var mk=JSON.parse(w.dataset.markers||'[]');
    var shp=JSON.parse(w.dataset.shapes||'[]');
    var c0=(w.dataset.center||'44.05,-123.09').split(',');
    var lat=+c0[0],lon=+c0[1],z=Math.max(3,Math.min(18,+(w.dataset.zoom||13)));
    var tmpl=w.dataset.tiles||
      'https://tile.openstreetmap.org/{z}/{x}/{y}.png'; // TEMPORARY (Q111): CARTO now wants a key
    /* B1 (2026-12-05): OpenStreetMap refuses a request with no Referer, and it
       refuses with a PICTURE ("Access blocked"), which loads like any tile: an
       onerror never fires. A page opened from file:// (the app's preview, a
       folder on a laptop) sends no Referer, so it asks for no tiles at all and
       draws the markers and shapes on a plain ground with a line saying why. */
    var offline=location.protocol==='file:';
    if(offline)tmpl='';
    var cv=document.createElement('canvas');w.appendChild(cv);
    var pop=document.createElement('div');pop.className='mappop';w.appendChild(pop);
    // shape LABELS are elements over the canvas, so a label's own CSS applies
    var lay=document.createElement('div');lay.className='maplabels';w.appendChild(lay);
    var lbl=shp.map(function(sp){if(!sp.l)return null;
      var b=document.createElement('div');b.className='maplabel';var t=document.createElement('span');
      var p=sp.lp||(sp.e?'tc':'tl'),r=p.charAt(0),c=p.length>1?p.charAt(1):'c';
      b.style.justifyContent=c==='l'?'flex-start':c==='r'?'flex-end':'center';
      b.style.alignItems=r==='t'?'flex-start':r==='b'?'flex-end':'center';
      t.textContent=sp.l;t.style.color=sp.lc||sp.c;t.style.fontSize=(12*(sp.ls||1))+'px';
      if(sp.lb)t.style.fontWeight='700';if(sp.li)t.style.fontStyle='italic';
      if(sp.lx)t.style.cssText+=';'+sp.lx;
      b.appendChild(t);lay.appendChild(b);return b;});
    var at=document.createElement('div');at.className='attrib';
    at.textContent=offline?(document.documentElement.lang==='es'?
        'Las calles aparecen cuando el sitio esta publicado':'Streets appear once the site is online')
      :(w.dataset.attrib||'© OpenStreetMap contributors');
    w.appendChild(at);
    var ctx=cv.getContext('2d'),tiles={},drag=null;
    function mx(lo,zz){return (lo+180)/360*Math.pow(2,zz);}
    function my(la,zz){var r=la*Math.PI/180;
      return (1-Math.log(Math.tan(r)+1/Math.cos(r))/Math.PI)/2*Math.pow(2,zz);}
    function ilon(x,zz){return x/Math.pow(2,zz)*360-180;}
    function ilat(y,zz){var n=Math.PI-2*Math.PI*y/Math.pow(2,zz);
      return 180/Math.PI*Math.atan(0.5*(Math.exp(n)-Math.exp(-n)));}
    function tile(zz,tx,ty){if(!tmpl)return null;var k=zz+'/'+tx+'/'+ty;
      if(tiles[k])return tiles[k].ok?tiles[k].img:null;
      var img=new Image();tiles[k]={img:img,ok:false};
      img.onload=function(){tiles[k].ok=true;draw();};
      img.src=tmpl.replace('{z}',zz).replace('{x}',tx).replace('{y}',ty);
      return null;}
    function draw(){
      var W=w.clientWidth,H=w.clientHeight;
      // 0-size guard: if the element isn't laid out yet (or is momentarily
      // hidden), retry next frame instead of sizing the canvas to 0 and
      // leaving a permanent blank/black box (the "black then works after
      // resize" bug, 2026-07-23).
      if(!W||!H){requestAnimationFrame(draw);return;}
      // only resize when it CHANGED — setting canvas.width clears the bitmap,
      // so redrawing at a stable size must not wipe it first
      if(cv.width!==W)cv.width=W;if(cv.height!==H)cv.height=H;
      ctx.fillStyle='#e8e6e1';ctx.fillRect(0,0,W,H);
      var cx=mx(lon,z),cy=my(lat,z),n=Math.pow(2,z);
      var x0=Math.floor(cx-W/512)-1,x1=Math.floor(cx+W/512)+1;
      var y0=Math.max(0,Math.floor(cy-H/512)-1),y1=Math.min(n-1,Math.floor(cy+H/512)+1);
      for(var ty=y0;ty<=y1;ty++)for(var tx=x0;tx<=x1;tx++){
        var im=tile(z,((tx%n)+n)%n,ty);
        if(im)ctx.drawImage(im,Math.round(W/2+(tx-cx)*256),Math.round(H/2+(ty-cy)*256));}
      // #3: drawn map SHAPES (under the markers) — rect/ellipse annotations
      shp.forEach(function(sp,i){
        var x1=W/2+(mx(sp.o1,z)-cx)*256,y1=H/2+(my(sp.a1,z)-cy)*256;
        var x2=W/2+(mx(sp.o2,z)-cx)*256,y2=H/2+(my(sp.a2,z)-cy)*256;
        var mnx=Math.min(x1,x2),mxx=Math.max(x1,x2);
        var mny=Math.min(y1,y2),mxy=Math.max(y1,y2);
        var b=lbl[i];if(b){b.style.left=mnx+'px';b.style.top=mny+'px';
          b.style.width=(mxx-mnx)+'px';b.style.height=(mxy-mny)+'px';}
        // its outline as a path: a polygon's vertices ("p"), else its box as an
        // ellipse or a rectangle; a perimeter ("pm") is dashed with no fill
        // (src/gis/polygon.hpp's dashes: 9 on, 6 off; keep the two in step)
        ctx.save();ctx.beginPath();
        if(sp.p&&sp.p.length>2){sp.p.forEach(function(v,k){
            var px=W/2+(mx(v[1],z)-cx)*256,py=H/2+(my(v[0],z)-cy)*256;
            if(k)ctx.lineTo(px,py);else ctx.moveTo(px,py);});ctx.closePath();
          // its further rings ("r": holes, parts), one subpath each: 'evenodd' leaves a hole empty
          (sp.r||[]).forEach(function(rg){rg.forEach(function(v,k){
            var px=W/2+(mx(v[1],z)-cx)*256,py=H/2+(my(v[0],z)-cy)*256;
            if(k)ctx.lineTo(px,py);else ctx.moveTo(px,py);});ctx.closePath();});}
        else if(sp.e)ctx.ellipse((mnx+mxx)/2,(mny+mxy)/2,(mxx-mnx)/2,(mxy-mny)/2,0,0,7);
        else ctx.rect(mnx,mny,mxx-mnx,mxy-mny);
        if(!sp.pm){ctx.globalAlpha=0.2;ctx.fillStyle=sp.c;ctx.fill('evenodd');}
        ctx.globalAlpha=sp.pm?1:0.9;ctx.strokeStyle=sp.c;ctx.lineWidth=2;
        if(sp.pm)ctx.setLineDash([9,6]);
        ctx.stroke();ctx.restore();});
      mk.forEach(function(m){
        var sx=W/2+(mx(m.lo,z)-cx)*256+(m.dx||0),sy=H/2+(my(m.la,z)-cy)*256+(m.dy||0);
        if(sx<-20||sx>W+20||sy<-20||sy>H+20)return;
        // marker SHAPE (matches the app): the outline is a port of
        // src/gis/marker.hpp's marker_outline — keep the two in step
        var R=7,f=m.s||'circle',o=mkOutline(f,(f==='pin'||f==='balloon')?8:R);
        if(f==='pin'||f==='balloon'){ctx.save();ctx.globalAlpha=0.24;ctx.fillStyle='#000';
          ctx.beginPath();ctx.ellipse(sx,sy,4.4,1.6,0,0,7);ctx.fill();ctx.restore();}
        ctx.beginPath();ctx.moveTo(sx+o.p[0][0],sy+o.p[0][1]);
        for(var i=1;i<o.p.length;i++)ctx.lineTo(sx+o.p[i][0],sy+o.p[i][1]);
        ctx.closePath();ctx.fillStyle=m.c;ctx.fill();
        ctx.lineWidth=1.6;ctx.strokeStyle='#fff';ctx.stroke();
        if(f==='pin'){ctx.beginPath();ctx.arc(sx+o.fx,sy+o.fy,2.9,0,7);ctx.fillStyle='#fff';ctx.fill();}
        m._sx=sx+o.fx;m._sy=sy+o.fy;});
    }
    function hit(e){var r=cv.getBoundingClientRect(),x=e.clientX-r.left,y=e.clientY-r.top;
      for(var i=0;i<mk.length;i++){var m=mk[i];
        if(m._sx!==undefined&&(x-m._sx)*(x-m._sx)+(y-m._sy)*(y-m._sy)<144)return m;}
      return null;}
    cv.addEventListener('mousedown',function(e){drag={x:e.clientX,y:e.clientY};});
    window.addEventListener('mouseup',function(){drag=null;});
    window.addEventListener('mousemove',function(e){
      if(drag){var cx=mx(lon,z),cy=my(lat,z);
        lon=ilon(cx-(e.clientX-drag.x)/256,z);lat=ilat(cy-(e.clientY-drag.y)/256,z);
        drag={x:e.clientX,y:e.clientY};draw();return;}
      var m=hit(e);if(m){var r=cv.getBoundingClientRect();
        pop.style.display='block';pop.style.left=(m._sx+12)+'px';pop.style.top=(m._sy-10)+'px';
        pop.textContent=m.n;}else pop.style.display='none';});
    cv.addEventListener('wheel',function(e){e.preventDefault();
      var nz=Math.max(3,Math.min(18,z+(e.deltaY<0?1:-1)));if(nz!==z){z=nz;draw();}},
      {passive:false});
    // draw when: laid out (rAF), fully loaded (fonts/CSS settled), and on
    // resize — the ResizeObserver debounced through rAF so a size change can
    // never feed back into a redraw loop
    var raf=0;function schedule(){if(raf)return;raf=requestAnimationFrame(function(){raf=0;draw();});}
    new ResizeObserver(schedule).observe(w);
    window.addEventListener('load',schedule);
    requestAnimationFrame(draw);
  });

  // ── the CALENDAR widget: month / week / 3-day, READ-ONLY. Entries link to
  // "add to Google Calendar"; the bar offers the .ics download. ───────────
  document.querySelectorAll('.calwidget').forEach(function(w){
    var ev=JSON.parse(w.dataset.events||'[]');
    /* B5 (2026-12-05): the block's `mode` (agenda | month) is the view it opens
       in. `agenda` is a dated list at every width; Month, Week and 3 days are
       still one press away. */
    var mode=w.dataset.mode==='month'?'month':'agenda',anchor=new Date();anchor.setHours(0,0,0,0);
    var MN=['January','February','March','April','May','June','July','August',
            'September','October','November','December'];
    var DN=['Sun','Mon','Tue','Wed','Thu','Fri','Sat'];
    function ymd(d){return d.getFullYear()+'-'+String(d.getMonth()+1).padStart(2,'0')+
      '-'+String(d.getDate()).padStart(2,'0');}
    function on(d){var k=ymd(d);return ev.filter(function(e){return e.d===k;})
      .sort(function(a,b){return (a.s||'').localeCompare(b.s||'');});}
    /* The renderer computed this (see gcal_url in render/site.cpp). The version
       that lived here parsed the time itself and got it wrong for every
       12-hour value in the database — which is what a flier prints, so that was
       every event. One parser, host-side, where the .ics writer's already is. */
    function glink(e){return e.g||'';}
    function ent(e){var a=document.createElement('a');
      a.className='ent'+(e.i?' inc':'');a.style.background=e.c;
      a.textContent=(e.s?e.s+' ':'')+(e.i?'⚠ ':'')+e.n;
      a.href=glink(e);a.target='_blank';a.rel='noopener';
      a.title='Add to Google Calendar';return a;}
    function render(){
      w.innerHTML='';
      var bar=document.createElement('div');bar.className='cal-bar';
      [['agenda','List'],['month','Month'],['week','Week'],['3day','3 days']].forEach(function(mm){
        var b=document.createElement('button');b.textContent=mm[1];
        if(mode===mm[0])b.className='on';
        b.onclick=function(){mode=mm[0];render();};bar.appendChild(b);});
      var prev=document.createElement('button');prev.textContent='‹';
      var today=document.createElement('button');today.textContent='Today';
      var next=document.createElement('button');next.textContent='›';
      var step=(mode==='month'||mode==='agenda')?0:(mode==='week'?7:3);
      prev.onclick=function(){step?anchor.setDate(anchor.getDate()-step)
        :anchor.setMonth(anchor.getMonth()-1);render();};
      next.onclick=function(){step?anchor.setDate(anchor.getDate()+step)
        :anchor.setMonth(anchor.getMonth()+1);render();};
      today.onclick=function(){anchor=new Date();anchor.setHours(0,0,0,0);render();};
      bar.appendChild(prev);bar.appendChild(today);bar.appendChild(next);
      var ti=document.createElement('span');ti.className='cal-title';
      ti.textContent=MN[anchor.getMonth()]+' '+anchor.getFullYear();bar.appendChild(ti);
      var links=document.createElement('span');links.className='cal-links';
      /* the .ics filename comes from the WIDGET, not from this script: a
         bilingual site writes one calendar per language (the SUMMARY of a
         VEVENT is prose, and prose has a language), so a hardcoded name here
         would hand a Spanish reader the English file. */
      links.innerHTML='<a href="'+(w.dataset.ics||'calendar.ics')+'" download>⤓ .ics</a> '+
        '(import into Google/Apple/Outlook)';
      bar.appendChild(links);w.appendChild(bar);
      var now=new Date();now.setHours(0,0,0,0);
      /* A PHONE GETS AN AGENDA, not a crushed month grid (2026-08-20).
         Seven columns across a 340px screen is ~48px a cell: a date number and
         an ellipsis. The data is fine; the SHAPE is wrong for the device. So on
         a narrow screen the month view renders the same events as a dated list,
         which is what a person checking "what is on this week" wants anyway.
         The CSS hides the table at the same breakpoint, so a browser with JS
         off still gets something legible. */
      var narrow=window.matchMedia&&window.matchMedia('(max-width:640px)').matches;
      if(mode==='agenda'||(mode==='month'&&narrow)){
        var ag=document.createElement('div');ag.className='agenda';
        ag.style.display='block';
        var m=anchor.getMonth(),y=anchor.getFullYear();
        var inMonth=ev.filter(function(e){var p=e.d.split('-');
          return +p[0]===y&&+p[1]===m+1;})
          .sort(function(a,b){return a.d.localeCompare(b.d)||
            (a.s||'').localeCompare(b.s||'');});
        if(!inMonth.length){var none=document.createElement('p');
          none.className='empty';none.textContent='Nothing this month.';
          ag.appendChild(none);}
        var byDay={};inMonth.forEach(function(e){(byDay[e.d]=byDay[e.d]||[]).push(e);});
        Object.keys(byDay).sort().forEach(function(k){
          var row=document.createElement('div');row.className='ag-day';
          var dd=new Date(k+'T12:00:00');
          var dt=document.createElement('div');dt.className='ag-date';
          dt.textContent=DN[dd.getDay()]+' '+dd.getDate();
          var it=document.createElement('div');it.className='ag-items';
          byDay[k].forEach(function(e){
            var a=document.createElement('a');
            a.href=glink(e);a.target='_blank';a.rel='noopener';
            var dot=document.createElement('span');dot.className='ag-dot';
            dot.style.background=e.c;a.appendChild(dot);
            a.appendChild(document.createTextNode(
              (e.s?e.s+' · ':'')+(e.i?'⚠ ':'')+e.n+(e.v?' · '+e.v:'')));
            it.appendChild(a);});
          row.appendChild(dt);row.appendChild(it);ag.appendChild(row);});
        w.appendChild(ag);
      }else if(mode==='month'){
        var t=document.createElement('table'),hr=t.insertRow();
        DN.forEach(function(d){var th=document.createElement('th');
          th.textContent=d;hr.appendChild(th);});
        var first=new Date(anchor.getFullYear(),anchor.getMonth(),1);
        var start=new Date(first);start.setDate(1-first.getDay());
        for(var r=0;r<6;r++){var row=t.insertRow();var any=false;
          for(var c=0;c<7;c++){var d=new Date(start);d.setDate(start.getDate()+r*7+c);
            var td=row.insertCell();
            if(d.getMonth()!==anchor.getMonth())td.className='other';
            else{any=true;
              if(d.getTime()===now.getTime())td.className='today';
              var dn=document.createElement('div');dn.className='dnum';
              dn.textContent=d.getDate();td.appendChild(dn);
              on(d).forEach(function(e){td.appendChild(ent(e));});}}
          if(!any&&r>3)t.deleteRow(-1);}
        w.appendChild(t);
      }else{
        var n=mode==='week'?7:3;
        var s=new Date(anchor);
        if(mode==='week')s.setDate(s.getDate()-s.getDay());
        var cols=document.createElement('div');cols.className='cols';
        cols.style.gridTemplateColumns='repeat('+n+',1fr)';
        for(var i=0;i<n;i++){var d=new Date(s);d.setDate(s.getDate()+i);
          var col=document.createElement('div');col.className='col';
          if(d.getTime()===now.getTime())col.className+=' today';
          var h4=document.createElement('h4');
          h4.textContent=DN[d.getDay()]+' '+d.getDate();col.appendChild(h4);
          var es=on(d);
          if(!es.length){var em=document.createElement('div');em.className='dnum';
            em.textContent='—';col.appendChild(em);}
          es.forEach(function(e){col.appendChild(ent(e));});
          cols.appendChild(col);}
        w.appendChild(cols);
      }
    }
    render();
    /* Rotating a phone, or dragging a desktop window narrow, crosses the
       breakpoint — and a widget that only picks its shape once shows the wrong
       one until a reload. Debounced, because resize fires continuously. */
    var rt;window.addEventListener('resize',function(){
      clearTimeout(rt);rt=setTimeout(render,150);});
  });
  /* ═══ THE SITE'S CHROME (2026-11-18, okf/concepts/website/chrome.md) ═══════
     Learned from a community hub the author pointed at: the header follows the
     visitor and gets out of the way, a second bar of the page's own sections
     forms under it and follows too, and a filter bar sticks while its list
     scrolls. Every one of these is CSS `position:sticky` with the header's
     height in a variable; the script only measures and toggles classes. */
  var head=document.querySelector('.site-head');
  function setHeadH(){if(head)document.documentElement.style.setProperty('--head-h',head.offsetHeight+'px');
    var sn=document.querySelector('.subnav');
    document.documentElement.style.setProperty('--sub-h',sn?sn.offsetHeight+'px':'0px');}
  setHeadH();
  if(head&&'ResizeObserver'in window)new ResizeObserver(setHeadH).observe(head);
  // the header condenses once the page has moved; the back-to-top appears later
  var totop=document.querySelector('.totop');
  var ticking=false;
  function onScroll(){ticking=false;var y=window.scrollY||0;
    if(head)head.classList.toggle('scrolled',y>24);
    if(totop)totop.classList.toggle('show',y>700);}
  window.addEventListener('scroll',function(){if(!ticking){ticking=true;requestAnimationFrame(onScroll);}},{passive:true});
  onScroll();
  // the phone's menu: one button, the nav as a sheet under the header
  var mb=document.querySelector('.menu-btn');
  if(mb&&head)mb.addEventListener('click',function(){
    var open=head.classList.toggle('nav-open');mb.setAttribute('aria-expanded',open?'true':'false');});
  if(head)head.querySelectorAll('nav a').forEach(function(a){a.addEventListener('click',function(){
    head.classList.remove('nav-open');if(mb)mb.setAttribute('aria-expanded','false');});});
  // the page's own sections: the link for the one being read is lit, and kept in view
  var sub=document.querySelector('.subnav');
  if(sub&&'IntersectionObserver'in window){
    var links={};sub.querySelectorAll('a[href^="#"]').forEach(function(a){links[a.getAttribute('href').slice(1)]=a;});
    var seen={};
    var so=new IntersectionObserver(function(es){
      es.forEach(function(en){seen[en.target.id]=en.isIntersecting?en.boundingClientRect.top:undefined;});
      // the topmost heading that has scrolled into the upper part of the screen
      var best=null,bt=Infinity;Object.keys(seen).forEach(function(id){var t=seen[id];if(t!==undefined&&t<bt){bt=t;best=id;}});
      if(!best)return;
      Object.keys(links).forEach(function(id){links[id].classList.toggle('on',id===best);});
      var a=links[best];if(a&&a.scrollIntoView&&sub.scrollWidth>sub.clientWidth){
        sub.scrollTo({left:a.offsetLeft-sub.clientWidth/2+a.offsetWidth/2,behavior:'smooth'});}
    },{rootMargin:'-20% 0px -55% 0px'});
    Object.keys(links).forEach(function(id){var el=document.getElementById(id);if(el)so.observe(el);});
  }

  /* ═══ THE FACET BAR (render/web_events.cpp) ══════════════════════════════
     Within one facet the chips are OR (north OR south); across facets AND
     (north AND ages 0-4); the Free switch and the search box AND on top. The
     renderer wrote every fact the decision needs onto the cards. */
  document.querySelectorAll('.facetbar').forEach(function(bar){
    var grid=document.getElementById(bar.getAttribute('data-for'));if(!grid)return;
    var cards=[].slice.call(grid.querySelectorAll('.card'));
    var search=bar.querySelector('.facet-search'),free=bar.querySelector('.facet-free');
    var count=bar.querySelector('.facet-count'),clear=bar.querySelector('.facet-clear');
    var empty=document.querySelector('.facet-empty[data-for="'+grid.id+'"]');
    var more=document.querySelector('.show-more[data-for="'+grid.id+'"]');
    function apply(){
      var on={};bar.querySelectorAll('.chip[aria-pressed="true"]').forEach(function(ch){
        var f=ch.parentNode.getAttribute('data-facet');(on[f]=on[f]||[]).push(ch.getAttribute('data-value'));});
      var q=search?search.value.trim().toLowerCase():'',fr=free&&free.checked;
      var active=q||fr||Object.keys(on).length;var n=0;
      cards.forEach(function(c){
        var fs=' '+(c.getAttribute('data-facets')||'')+' ';
        var ok=Object.keys(on).every(function(f){return on[f].some(function(v){return fs.indexOf(' '+v+' ')>-1;});});
        if(ok&&fr)ok=c.getAttribute('data-free')==='1';
        if(ok&&q)ok=((c.getAttribute('data-tags')||'')+' '+c.textContent).toLowerCase().indexOf(q)>-1;
        c.classList.toggle('filtered-out',!ok);
        // a filter shows every match: paging is for browsing, not for finding
        c.classList.toggle('paged',!!active);
        if(ok)n++;});
      if(count)count.textContent=n+' '+count.getAttribute(n===1?'data-one':'data-many');
      if(clear)clear.hidden=!active;
      if(empty)empty.hidden=n>0;
      if(more)more.hidden=!!active||!grid.querySelector('.card[data-more]:not(.revealed)');
    }
    bar.addEventListener('click',function(e){var ch=e.target.closest('.chip[data-value]');if(!ch)return;
      ch.setAttribute('aria-pressed',ch.getAttribute('aria-pressed')==='true'?'false':'true');apply();});
    if(search)search.addEventListener('input',apply);
    if(free)free.addEventListener('change',apply);
    if(clear)clear.addEventListener('click',function(){
      bar.querySelectorAll('.chip[aria-pressed="true"]').forEach(function(ch){ch.setAttribute('aria-pressed','false');});
      if(search)search.value='';if(free)free.checked=false;apply();});
  });
  // SHOW MORE: the next page of cards; with scripting off every card was shown
  document.querySelectorAll('.show-more').forEach(function(b){
    var grid=document.getElementById(b.getAttribute('data-for'));if(!grid)return;
    var step=+grid.getAttribute('data-page')||12;
    b.addEventListener('click',function(){
      var hidden=[].slice.call(grid.querySelectorAll('.card[data-more]:not(.revealed)'));
      hidden.slice(0,step).forEach(function(c){c.classList.add('revealed');});
      if(hidden.length<=step)b.hidden=true;});
  });

  /* ═══ THE GALLERY (render/web_gallery.cpp, website/gallery.md) ═══════════
     Views switch a class. Filters (tags OR'd, colours OR'd, the two AND'd)
     hide figures. The viewer reads the figure's data-* and never fetches
     anything: what it shows, the renderer already decided may be shown. */
  document.querySelectorAll('.gx').forEach(function(gx){
    var figs=[].slice.call(gx.querySelectorAll('.gx-item'));
    var count=gx.querySelector('.gx-count'),clear=gx.querySelector('.gx-clear'),none=gx.querySelector('.gx-none');
    var L=function(k){return gx.getAttribute('data-l-'+k)||k;};
    gx.querySelectorAll('.gx-views button').forEach(function(b){b.addEventListener('click',function(){
      gx.setAttribute('data-view',b.getAttribute('data-v'));
      gx.querySelectorAll('.gx-views button').forEach(function(o){o.setAttribute('aria-pressed',o===b?'true':'false');});});});
    function filter(){
      var tags=[],cols=[];gx.querySelectorAll('.gx-chips .chip[aria-pressed="true"]').forEach(function(c){
        (c.getAttribute('data-k')==='c'?cols:tags).push(c.getAttribute('data-val'));});
      var n=0;figs.forEach(function(f){
        var t=' '+(f.getAttribute('data-tags')||'')+' ',fm=' '+(f.getAttribute('data-fam')||'')+' ';
        var ok=(!tags.length||tags.some(function(v){return t.indexOf(' '+v+' ')>-1;}))&&
               (!cols.length||cols.some(function(v){return fm.indexOf(' '+v+' ')>-1;}));
        f.hidden=!ok;if(ok)n++;});
      gx.querySelectorAll('.gx-album').forEach(function(a){a.hidden=!a.querySelector('.gx-item:not([hidden])');});
      if(count)count.textContent=n+' '+count.getAttribute(n===1?'data-one':'data-many');
      if(clear)clear.hidden=!(tags.length||cols.length);if(none)none.hidden=n>0;
    }
    function press(kind,val,only){gx.querySelectorAll('.gx-chips .chip').forEach(function(c){
      if(only)c.setAttribute('aria-pressed','false');
      if(c.getAttribute('data-k')===kind&&c.getAttribute('data-val')===val)c.setAttribute('aria-pressed','true');});filter();}
    gx.addEventListener('click',function(e){var c=e.target.closest('.gx-chips .chip');if(!c)return;
      c.setAttribute('aria-pressed',c.getAttribute('aria-pressed')==='true'?'false':'true');filter();});
    if(clear)clear.addEventListener('click',function(){gx.querySelectorAll('.gx-chips .chip').forEach(function(c){
      c.setAttribute('aria-pressed','false');});filter();});

    // ── the viewer ──
    var v=null,cur=-1,noinfo=gx.hasAttribute('data-noinfo');
    function el(tag,cls,txt){var e=document.createElement(tag);if(cls)e.className=cls;if(txt!=null)e.textContent=txt;return e;}
    function build(){
      v=el('div','gv');v.hidden=true;v.setAttribute('role','dialog');v.setAttribute('aria-modal','true');
      v.innerHTML='<button class="gv-x" aria-label="close">×</button><button class="gv-prev" aria-label="previous">‹</button>'+
        '<figure class="gv-stage"><img alt=""></figure><button class="gv-next" aria-label="next">›</button>'+
        '<aside class="gv-info"></aside><div class="gv-pos"></div>';
      document.body.appendChild(v);
      v.querySelector('.gv-x').onclick=close;v.querySelector('.gv-prev').onclick=function(){step(-1);};
      v.querySelector('.gv-next').onclick=function(){step(1);};
      v.addEventListener('click',function(e){if(e.target===v||e.target.classList.contains('gv-stage'))close();});
      var sx=null;v.addEventListener('touchstart',function(e){sx=e.touches[0].clientX;},{passive:true});
      v.addEventListener('touchend',function(e){if(sx===null)return;var dx=e.changedTouches[0].clientX-sx;sx=null;
        if(Math.abs(dx)>50)step(dx<0?1:-1);});
    }
    function shown(){return figs.filter(function(f){return !f.hidden&&!(f.closest('.gx-album')||{}).hidden;});}
    function open(f){if(!v)build();var list=shown();cur=list.indexOf(f);if(cur<0){list=figs;cur=figs.indexOf(f);}
      paint(list);v.hidden=false;document.documentElement.classList.add('gv-open');
      try{history.replaceState(null,'','#p='+encodeURIComponent(f.getAttribute('data-name')));}catch(_){}
      v.querySelector('.gv-x').focus();}
    function close(){if(!v)return;v.hidden=true;document.documentElement.classList.remove('gv-open');
      try{history.replaceState(null,'',location.pathname+location.search);}catch(_){}}
    function step(d){var list=shown();if(!list.length)return;var f=list[cur];var i=list.indexOf(f);
      cur=((i<0?cur:i)+d+list.length)%list.length;paint(list);
      try{history.replaceState(null,'','#p='+encodeURIComponent(list[cur].getAttribute('data-name')));}catch(_){}}
    function row(info,label,val){if(!val)return;var d=el('div','gv-row');d.appendChild(el('span','k',label));
      d.appendChild(el('span','v',val));info.appendChild(d);}
    function paint(list){
      var f=list[cur];if(!f)return;var g=function(k){return f.getAttribute('data-'+k)||'';};
      var img=v.querySelector('.gv-stage img');img.src=g('full');img.alt=g('cap');
      v.querySelector('.gv-stage').style.background=getComputedStyle(f).getPropertyValue('--dom')||'';
      v.querySelector('.gv-pos').textContent=(cur+1)+' '+L('of')+' '+list.length;
      var info=v.querySelector('.gv-info');info.innerHTML='';
      info.appendChild(el('h3',null,g('cap')));
      if(g('date'))info.appendChild(el('p','meta',g('date')));
      row(info,L('album'),g('album'));row(info,L('with'),g('feat'));
      if(!noinfo){
        row(info,L('camera'),g('cam'));
        if(g('exp'))info.appendChild(el('p','gv-exp',g('exp')));
        row(info,L('taken'),g('taken'));
        var pal=g('pal');if(pal){var pr=el('div','gv-pal');pr.setAttribute('aria-label',L('colors'));
          pal.split(',').forEach(function(hx){var s=el('span','sw');s.style.background=hx;s.title=hx;pr.appendChild(s);});
          info.appendChild(el('p','k',L('colors')));info.appendChild(pr);
          // the photo's colour families are chips too: one tap finds its neighbours
          var fams=(g('fam')||'').split(' ').filter(Boolean);
          if(fams.length){var fr=el('div','gv-chips');fams.forEach(function(fm){
            var src=gx.querySelector('.gx-chips .chip[data-k="c"][data-val="'+fm+'"]');if(!src)return;
            var b=el('button','chip sw');b.innerHTML=src.innerHTML.replace(/<span class="n">.*?<\/span>/,'');
            b.onclick=function(){close();press('c',fm,true);gx.scrollIntoView({behavior:'smooth'});};fr.appendChild(b);});
            info.appendChild(fr);}}
        row(info,L('file'),g('file'));
      }
      var tg=(g('tags')||'').split(' ').filter(Boolean);
      if(tg.length){var tr=el('div','gv-chips');tg.forEach(function(t){
        var src=gx.querySelector('.gx-chips .chip[data-k="t"][data-val="'+t.replace(/"/g,'')+'"]');
        var b=el('button','chip',src?src.firstChild.textContent.trim():t);
        if(src)b.onclick=function(){close();press('t',t,true);gx.scrollIntoView({behavior:'smooth'});};
        else b.disabled=true;tr.appendChild(b);});info.appendChild(tr);}
      var acts=el('p','gv-acts');var a=el('a','btn ghost small',L('open'));a.href=g('full');a.target='_blank';a.rel='noopener';
      acts.appendChild(a);
      if(navigator.clipboard){var cp=el('button','btn ghost small',L('copy'));cp.onclick=function(){
        navigator.clipboard.writeText(location.href).then(function(){cp.textContent=L('copied');});};acts.appendChild(cp);}
      info.appendChild(acts);
    }
    figs.forEach(function(f){var a=f.querySelector('.gx-link');if(!a)return;
      a.addEventListener('click',function(e){if(e.metaKey||e.ctrlKey||e.shiftKey)return;e.preventDefault();open(f);});});
    document.addEventListener('keydown',function(e){if(!v||v.hidden)return;
      if(e.key==='Escape')close();else if(e.key==='ArrowRight')step(1);else if(e.key==='ArrowLeft')step(-1);});
    // a shared link to one photo opens it
    var m=/^#p=(.+)$/.exec(location.hash||'');
    if(m){var want=decodeURIComponent(m[1]);var f=figs.filter(function(x){return x.getAttribute('data-name')===want;})[0];
      if(f){f.scrollIntoView();open(f);}}
  });
})();

/* ═══ MOTION, INTERACTION AND LAYERS (2026-12-05) ═══════════════════════════
   okf/concepts/website/motion.md and layers.md. The renderer decided every
   effect and wrote it into the markup as a word (data-motion, data-loop,
   data-hover, data-reaction …, render/web_motion.hpp); this only REACTS to
   those words. The page is complete without it: every heading's sentence is in
   its HTML, every count's number, every layer where it was put. A visitor who
   asks for less motion, and a `theme.motion 0` site, get none of this. */
(function(){
  var body=document.body;
  var still=(window.matchMedia&&window.matchMedia('(prefers-reduced-motion:reduce)').matches)||
    body.classList.contains('still');
  var fine=window.matchMedia&&window.matchMedia('(hover:hover) and (pointer:fine)').matches;
  var raf=window.requestAnimationFrame||function(f){return setTimeout(f,16);};
  function onIn(el,fn,once){ // fn when el comes into view (at once without an observer)
    if(!('IntersectionObserver'in window)){fn();return;}
    var io=new IntersectionObserver(function(es){es.forEach(function(e){
      if(e.isIntersecting){fn();if(once!==false)io.disconnect();}});},{threshold:.2});
    io.observe(el);
  }

  // ── staggered children: number the cards and tiles of a staggered block ──
  document.querySelectorAll('.fx[data-stagger]').forEach(function(fx){
    if(still)return;
    var grid=fx.querySelector('.cards,.gallery,.gx-grid,.dl-set,.wrow');
    if(!grid)return;
    Array.prototype.forEach.call(grid.children,function(c,i){
      c.classList.add('stg');c.style.setProperty('--ci',Math.min(i,24));});
  });

  // ── `lines`: which line is each word on? (it depends on the width) ─────
  function lines(){document.querySelectorAll('.fx[data-motion=lines] .mt').forEach(function(mt){
    var top=null,l=-1;mt.querySelectorAll('.wi').forEach(function(w){
      var t=w.parentNode.offsetTop;if(t!==top){top=t;l++;}w.style.setProperty('--l',l);});});}
  lines();
  if('ResizeObserver'in window){var lro=new ResizeObserver(function(){raf(lines);});
    document.querySelectorAll('.fx[data-motion=lines]').forEach(function(f){lro.observe(f);});}

  // ── `rotate-words`: the slot cycles through its list ─────────────────────
  document.querySelectorAll('.rw[data-words]').forEach(function(rw){
    var words=(rw.getAttribute('data-words')||'').split('|');if(words.length<2||still)return;
    var w=rw.querySelector('.rw-w'),i=0;
    // the slot keeps the width of its widest word, so the sentence does not jump
    var probe=document.createElement('span');probe.className='rw-w';probe.style.visibility='hidden';
    probe.style.position='absolute';rw.appendChild(probe);var mx=0;
    words.forEach(function(x){probe.textContent=x;mx=Math.max(mx,probe.offsetWidth);});rw.removeChild(probe);
    if(mx)rw.style.minWidth=mx+'px';
    setInterval(function(){
      if(document.hidden)return;
      w.classList.add('out');
      setTimeout(function(){i=(i+1)%words.length;w.textContent=words[i];
        w.classList.remove('out');w.classList.add('pre');void w.offsetWidth;w.classList.remove('pre');},380);
    },2600);
  });

  // ── `scramble`: letters decode from random glyphs into the words ─────────
  document.querySelectorAll('.fx[data-motion=scramble] .scr').forEach(function(sc){
    var text=sc.getAttribute('data-text')||sc.textContent;if(still)return;
    var G='ABCDEFGHIJKLMNOPQRSTUVWXYZ#%&*+=?!0123456789';
    var fx=sc.closest('.fx');var delay=parseInt(getComputedStyle(fx).getPropertyValue('--md'))||0;
    sc.textContent=text.replace(/\S/g,function(){return G[Math.random()*G.length|0];});
    onIn(fx,function(){setTimeout(function(){
      var f=0,n=text.length;(function tick(){
        f++;var done=Math.floor(f/2.2);
        sc.textContent=text.split('').map(function(ch,k){
          return k<done||/\s/.test(ch)?ch:G[Math.random()*G.length|0];}).join('');
        if(done<n)raf(tick);else sc.textContent=text;})();},delay);});
  });

  // ── count-up stats: the final number is already on the page ──────────────
  document.querySelectorAll('.stat-num[data-count]').forEach(function(el){
    if(still)return;
    var to=parseFloat(el.getAttribute('data-count'))||0,dec=+el.getAttribute('data-dec')||0;
    var pre=el.getAttribute('data-pre')||'',suf=el.getAttribute('data-suf')||'',grp=el.hasAttribute('data-group');
    function fmt(v){var s=v.toFixed(dec);if(grp){var p=s.split('.');p[0]=p[0].replace(/\B(?=(\d{3})+(?!\d))/g,',');s=p.join('.');}
      return pre+s+suf;}
    var final=el.textContent;el.textContent=fmt(0);
    onIn(el,function(){var t0=null,D=1600;(function step(t){if(t0===null)t0=t;var k=Math.min(1,(t-t0)/D);
      var e=1-Math.pow(1-k,3);el.textContent=k<1?fmt(to*e):final;if(k<1)raf(step);})(performance.now());});
  });

  // ── REACTIONS: a block does something when another is touched ────────────
  document.querySelectorAll('.fx[data-react-to]').forEach(function(me){
    var trig=document.getElementById(me.getAttribute('data-react-to'));if(!trig)return;
    var on=me.getAttribute('data-react-on')||'hover';
    function set(v){me.classList.toggle('re-on',v);}
    // a one-shot reaction (jump, shake, pulse) plays again on the next touch
    function again(){me.classList.remove('re-on');void me.offsetWidth;me.classList.add('re-on');}
    var oneshot=/^(jump|shake|pulse)$/.test(me.getAttribute('data-reaction'));
    if(on==='click'){trig.addEventListener('click',function(){oneshot?again():set(!me.classList.contains('re-on'));});
      trig.style.cursor='pointer';}
    else if(on==='view'){onIn(trig,function(){oneshot?again():set(true);});}
    else{
      trig.addEventListener('mouseenter',function(){oneshot?again():set(true);});
      trig.addEventListener('mouseleave',function(){if(!oneshot)set(false);});
      trig.addEventListener('focusin',function(){oneshot?again():set(true);});
      trig.addEventListener('focusout',function(){if(!oneshot)set(false);});
    }
  });

  // ── HOVER that follows the pointer: tilt, spotlight, magnetic ───────────
  if(fine&&!still)document.querySelectorAll('.fx[data-hover=tilt],.fx[data-hover=spotlight],.fx[data-hover=magnetic]').forEach(function(fx){
    var kind=fx.getAttribute('data-hover'),l=fx.querySelector('.fx-l');
    fx.addEventListener('pointermove',function(e){
      var r=fx.getBoundingClientRect(),x=(e.clientX-r.left)/r.width,y=(e.clientY-r.top)/r.height;
      l.style.setProperty('--mx',(x*100)+'%');l.style.setProperty('--my',(y*100)+'%');
      if(kind==='tilt'){fx.classList.add('tilting');
        l.style.setProperty('--ry',((x-.5)*12)+'deg');l.style.setProperty('--rx',((.5-y)*10)+'deg');}
      if(kind==='magnetic'){l.style.setProperty('--tx',((x-.5)*14)+'px');l.style.setProperty('--ty',((y-.5)*10)+'px');}
    });
    fx.addEventListener('pointerleave',function(){fx.classList.remove('tilting');
      ['--rx','--ry','--tx','--ty'].forEach(function(p){l.style.removeProperty(p);});});
  });

  // ── POINTER DEPTH and the TRAIL share one spring-smoothed pointer ────────
  var deep=document.querySelectorAll('.fx[data-depth]').length>0;
  var trail=null,cur=body.className.match(/cursor-(dot|ring|blend)/);
  if(cur&&fine&&!still){trail=document.createElement('div');trail.className='cursor-trail';
    trail.setAttribute('aria-hidden','true');body.appendChild(trail);
    document.addEventListener('mouseover',function(e){
      trail.classList.toggle('over',!!(e.target.closest&&e.target.closest('a,button,summary,input,label,.fx[data-hover]')));});
    document.addEventListener('mouseleave',function(){trail.classList.remove('on');});}
  if((deep||trail)&&fine&&!still){
    var tx=innerWidth/2,ty=innerHeight/2,x=tx,y=ty,vx=0,vy=0,run=false;
    function loop(){ // spring: stiffness .12, damping .72 (the benchmark's mouse store, generically)
      vx=(vx+(tx-x)*.12)*.72;vy=(vy+(ty-y)*.12)*.72;x+=vx;y+=vy;
      if(trail)trail.style.transform='translate('+x+'px,'+y+'px)';
      if(deep){var r=document.documentElement.style;
        r.setProperty('--px',((x/innerWidth)*2-1).toFixed(3));r.setProperty('--py',((y/innerHeight)*2-1).toFixed(3));}
      if(Math.abs(vx)+Math.abs(vy)+Math.abs(tx-x)+Math.abs(ty-y)>.1)raf(loop);else run=false;}
    document.addEventListener('pointermove',function(e){if(e.pointerType!=='mouse')return;
      tx=e.clientX;ty=e.clientY;if(trail)trail.classList.add('on');if(!run){run=true;raf(loop);}},{passive:true});
  }

  // ── SCROLL: pinned rows, reading progress, and parallax where CSS cannot ─
  var pins=[].slice.call(document.querySelectorAll('.band.pin'));
  var hasSDA=window.CSS&&CSS.supports&&CSS.supports('animation-timeline:view()');
  var pars=hasSDA?[]:[].slice.call(document.querySelectorAll('.fx[data-parallax]>.fx-p,.hero-bg.par,.band-bg.par'));
  var bar=null;
  if(!still&&document.querySelector('.subnav')){bar=document.createElement('div');bar.className='readbar';
    bar.setAttribute('aria-hidden','true');body.appendChild(bar);}
  if(!still&&(pins.length||pars.length||bar)){
    var ticking=false;
    function onScroll(){ticking=false;var vh=innerHeight;
      pins.forEach(function(b){var row=b.querySelector('.pin-row'),st=b.querySelector('.pin-stick');if(!row||!st)return;
        var r=b.getBoundingClientRect(),span=r.height-vh,k=span>0?Math.min(1,Math.max(0,-r.top/span)):0;
        var dist=Math.max(0,row.scrollWidth-st.clientWidth);row.style.transform='translateX('+(-k*dist)+'px)';});
      pars.forEach(function(p){var host=p.classList.contains('fx-p')?p.parentNode:p;
        var r=host.getBoundingClientRect(),k=(r.top+r.height/2-vh/2)/(vh/2+r.height/2);
        var pl=parseFloat(getComputedStyle(host).getPropertyValue('--pl'))||1;
        k=Math.max(-1,Math.min(1,k));
        p.style.transform=p.classList.contains('fx-p')?'translateY('+(k*pl*56)+'px)':'translateY('+(k*pl*-9)+'%) scale(1.2)';});
      if(bar){var d=document.documentElement,h=d.scrollHeight-vh;bar.style.transform='scaleX('+(h>0?Math.min(1,scrollY/h):0)+')';}
    }
    /* A PINNED BAND IS AS TALL AS ITS ROW HAS TO TRAVEL (2026-12-05). The
       stylesheet can only guess from the number of blocks, and four cards
       guessed at nearly three screens of scrolling for one screen of sideways
       travel. Here the real distance is known: one screen to hold still in,
       plus the row's overflow. Only while the row is actually pinned (not on a
       phone, where the band is a swipeable track and keeps its own height). */
    function sizePins(){pins.forEach(function(b){var row=b.querySelector('.pin-row'),st=b.querySelector('.pin-stick');
      if(!row||!st)return;b.style.height='';
      if(getComputedStyle(st).position!=='sticky')return;
      b.style.height=Math.round(innerHeight+Math.max(0,row.scrollWidth-st.clientWidth))+'px';});}
    sizePins();addEventListener('load',function(){sizePins();onScroll();});
    addEventListener('scroll',function(){if(!ticking){ticking=true;raf(onScroll);}},{passive:true});
    addEventListener('resize',function(){sizePins();onScroll();});onScroll();
  }

  // ── BACKGROUND VIDEO: the poster for anyone who asks for less ────────────
  var save=navigator.connection&&navigator.connection.saveData;
  document.querySelectorAll('video.bgvid').forEach(function(v){
    if(still||save){v.removeAttribute('autoplay');try{v.pause();}catch(e){}
      if(!v.getAttribute('poster'))v.style.display='none';return;}
    // off screen it pauses: a looping video nobody can see is a battery spent
    if('IntersectionObserver'in window)new IntersectionObserver(function(es){es.forEach(function(e){
      if(e.isIntersecting){var p=v.play();if(p&&p.catch)p.catch(function(){});}else v.pause();});}).observe(v);
  });
})();
