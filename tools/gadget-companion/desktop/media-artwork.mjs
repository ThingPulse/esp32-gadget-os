import {nativeImage} from 'electron';
import {bitmapToRgb565} from '../src/media-macos-source.mjs';
export function nativeArtwork(bytes) {
  const image=nativeImage.createFromBuffer(bytes);
  if(image.isEmpty())return null;
  const {width,height}=image.getSize(),scale=160/Math.max(width,height);
  const w=Math.max(1,Math.round(width*scale)),h=Math.max(1,Math.round(height*scale));
  const bitmap=image.resize({width:w,height:h,quality:'best'}).toBitmap();
  const canvas=Buffer.alloc(160*160*4),x=Math.floor((160-w)/2),y=Math.floor((160-h)/2);
  for(let row=0;row<h;row++)bitmap.copy(canvas,((y+row)*160+x)*4,row*w*4,(row+1)*w*4);
  return bitmapToRgb565(canvas);
}
