"""the film: linear light -> picture. one curve for every layer"""
import numpy as np, os
import cv2, OpenEXR
def exr(p):
    c=OpenEXR.File(p).channels(); k=next(iter(c)); a=c[k].pixels if len(c)==1 else np.stack([c[n].pixels for n in 'RGB'],2); return np.ascontiguousarray(a[...,:3]).astype(np.float32)
def bloom(a,s=1.0,amt=.10):
    h=cv2.resize(np.maximum(a-.8,0).clip(0,12),None,fx=.25,fy=.25,interpolation=cv2.INTER_AREA); o=sum(cv2.GaussianBlur(h,(0,0),x*s)*w for x,w in((3,.5),(9,.32),(26,.18))); return a+np.float32([1,.72,.50])*amt*6*cv2.resize(o,(a.shape[1],a.shape[0]),interpolation=cv2.INTER_LINEAR)
def film(a,ev=0.):
    a=a*2**ev; l=a.max(2,keepdims=True); m=a.mean(2,keepdims=True); a=a+(m-a)*np.clip((l-1.2)/9,0,.65)       # the brightest light bleaches
    f=lambda q:(q*(2.51*q+.03))/(q*(2.43*q+.59)+.14); t=np.maximum(a.max(2,keepdims=True),1e-6); c=.35*f(a)+.65*a/t*f(t); return np.clip(c,0,1)**(1/2.2)
def save(a,p,q=93): cv2.imwrite(p,(a[...,::-1]*255+.5).astype(np.uint8),[cv2.IMWRITE_JPEG_QUALITY,q])
