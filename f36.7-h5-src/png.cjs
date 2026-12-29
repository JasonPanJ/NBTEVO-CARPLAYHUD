const fs=require('fs'), path=require('path'), zlib=require('zlib');
const at=p=>path.resolve(__dirname,p);
function u32(v){const b=Buffer.alloc(4);b.writeUInt32BE(v>>>0);return b}
function chunk(t,body){
  const data=Buffer.concat([Buffer.from(t),body]);
  let c=0xffffffff;
  for(const v of data){ c^=v;for(let k=0;k<8;k++) c=(c>>>1)^((c&1)?0xedb88320:0); }
  return Buffer.concat([u32(body.length),data,u32(~c)]);
}
function png(w,h,rgb){
  if(rgb.length!=w*h*3)throw Error('frame size');
  const data=Buffer.alloc((1+w*3)*h);
  for(let y=0;y<h;y++)rgb.copy(data,y*(1+w*3)+1,y*w*3,(y+1)*w*3);
  return Buffer.concat([Buffer.from('89504e470d0a1a0a','hex'),
    chunk('IHDR',Buffer.concat([u32(w),u32(h),Buffer.from([8,2,0,0,0])])),
    chunk('IDAT',zlib.deflateSync(data)),chunk('IEND',Buffer.alloc(0))]);
}
module.exports=png;
