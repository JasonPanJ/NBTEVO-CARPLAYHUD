// Use the host renderer's real pixel output and the default 6WB 4:4:4 steps.
const fs=require('node:fs'), path=require('node:path'), assert=require('node:assert/strict');
const png=require('./png.cjs'), vm=require('node:vm');
// Keep the preview separate from the installer until packaging.
const target=path.resolve(__dirname,'out/preview');
const profiles=['无模式信号','SPORT','SPORT+','COMFORT','COMFORT+','ECO PRO','ECO PRO+'];
const layouts=[0,1,2], lights=[0,1], views={};
function frame(key){
  const src=fs.readFileSync(path.join(__dirname,'out',key+'.raw'));
  const rgb=Buffer.alloc(192*96*3);
  assert.equal(src.length,192*96*4);
  for(let i=0;i<192*96;++i)for(let k=0;k<3;++k)
    rgb[i*3+k]=Math.min(15,(src[i*4+2-k]+8)>>4)*17;
  return rgb;
}
function add(key){
  views[key]='data:image/png;base64,'+png(192,96,frame(key)).toString('base64');
}
for(const light of lights){
  for(const mode of profiles.keys())for(const layout of layouts)
    add(['palette',mode,light,layout].join('-'));
  add('parking-'+light);
  add('shift-'+light);
}
const html=fs.readFileSync(path.join(__dirname,'preview.html'),'utf8')
    .replace('@@VIEWS@@',JSON.stringify(views)).replace('@@NAMES@@',JSON.stringify(profiles));
// Exercise the embedded page including the active controls, without a browser dependency.
assert.equal(html.match(/data:image\/png;base64,/g).length,46);
assert(!html.includes('@@'));
const elements={};
for(const [,id] of html.matchAll(/ id="([^"]+)"/g)){
  assert(!elements[id]);
  elements[id]={setAttribute(name,value){this[name]=String(value)}};
}
const options=[...html.matchAll(/<option value="(\d)"( selected)?>([^<]+)<\/option>/g)];
assert.equal(options.length,profiles.length);
for(const [,mode,,label] of options)assert.equal(label,profiles[mode]);
elements.profile.value=options.find(match=>match[2])[1];
vm.runInNewContext(html.match(/<script>([\s\S]+)<\/script>/)[1],{document:{getElementById:id=>elements[id]}});
function check(mode,layout,sample='standard'){
  assert.equal(elements.profile.value,String(mode));
  for(const id of layouts)assert.equal(elements['layout-'+id]['aria-pressed'],String(id===layout));
  for(const id of ['standard','parking','shift'])assert.equal(elements[id]['aria-pressed'],String(id===sample));
  for(const light of lights){
    const id=sample==='standard'?['palette',mode,light,layout].join('-'):sample+'-'+light;
    assert.equal(elements[light?'night':'day'].src,views[id]);
  }
  assert(elements.caption.textContent.includes(profiles[mode]));
  const rpm=sample==='shift'?'6,600':sample==='parking'?'800':'3,200';
  assert.equal(elements.caption.textContent.includes(rpm),layout!==1);
}
check(3,2);
for(const mode of profiles.keys())for(const layout of layouts){
  elements.profile.value=String(mode);
  elements.profile.onchange();
  elements['layout-'+layout].onclick();
  check(mode,layout);
}
elements['layout-0'].onclick();
elements.parking.onclick(); check(3,2,'parking');
elements.shift.onclick(); check(1,2,'shift');
elements.standard.onclick(); check(1,2);
elements.parking.onclick();
elements['layout-1'].onclick(); check(3,1);
elements.shift.onclick();
elements.profile.value='5';
elements.profile.onchange(); check(5,2);

// COMFORT at 3,200 RPM, 4th gear. Full, compact, digital. Day above night.
const width=layouts.length*192*2, height=lights.length*96*2;
const grid=Buffer.alloc(width*height*3);
for(const r of lights)for(const c of layouts) {
  const rgb=frame('palette-3-'+r+'-'+c);
  for(let y=0;y<192;y++)for(let x=0;x<384;x++){
    const i=((y>>1)*192+(x>>1))*3;
    const j=((r*192+y)*width+c*384+x)*3;
    rgb.copy(grid,j,i,i+3);
  }
}
fs.mkdirSync(target,{recursive:true});
fs.writeFileSync(path.join(target,'F36.7-H5.html'),html);
fs.writeFileSync(path.join(target,'F36.7-H5.png'),png(width,height,grid));
console.log('PASS 46 quantized previews, 3 layouts, 7 profiles, day/night and sample controls');
