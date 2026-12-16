static void *h_faceopen(const Face *v) {
  if(!*v->ps)return 0;
  CFStringRef n=CFStringCreateWithCString(0,v->ps,kCFStringEncodingUTF8);
  if(!n)return 0;
  CTFontRef f=CTFontCreateWithName(n,1024,0);
  if(f){
    CFStringRef a=CTFontCopyPostScriptName(f);
    if(!a||!CFEqual(a,n))CFRelease(f),f=0;
    if(a)CFRelease(a);
  }
  return CFRelease(n),(void *)f;
}
static void h_faceclose(void *font) { CFRelease(font); }
static void h_glyph(void *ctx,const CGPathElement *e) {
  TPath *t=ctx;
  if(e->type==kCGPathElementCloseSubpath)return t_closepath(t);
  CGPoint *p=e->points;
  V a={(float)p->x,(float)p->y};
  if(e->type==kCGPathElementMoveToPoint)return t_move(t,a);
  if(e->type==kCGPathElementAddLineToPoint)return t_lineto(t,a);
  V b={(float)p[1].x,(float)p[1].y};
  if(e->type==kCGPathElementAddQuadCurveToPoint)return t_quadto(t,a,b);
  t_cubicto(t,a,b,(V){(float)p[2].x,(float)p[2].y});
}
static int h_faceline(void *font,const char *p,int len,float track,int align,float y,TChar *ch,Shape *out,float *width) {
  if(!len)return *ch=(TChar){0},*width=0,0;
  @autoreleasepool {
    NSString *s=[[[NSString alloc] initWithBytes:p length:len encoding:NSUTF8StringEncoding] autorelease];
    if(!s)return -1;
    NSMutableAttributedString *a=[[[NSMutableAttributedString alloc] initWithString:s attributes:@{(id)kCTFontAttributeName:(id)font}] autorelease];
    if(track&&s.length>1)[a addAttribute:(id)kCTKernAttributeName value:@(track*1024) range:NSMakeRange(0,[s rangeOfComposedCharacterSequenceAtIndex:s.length-1].location)];
    CTLineRef l=CTLineCreateWithAttributedString((CFAttributedStringRef)a);
    if(!l)return -1;
    *width=CTLineGetTypographicBounds(l,0,0,0)/1024;
    float shift=-.5f*(*width)*align;
    int n=0,idx=0;const char *q=p;
    for(;;) {
      ch[n]=(TChar){q-p,idx,(float)(CTLineGetOffsetForStringIndex(l,idx,0)/1024)+shift};
      if(q==p+len)break;
      idx+=1+(utf_read(&q)>65535),n++;
    }
    TPath t={.s=out};
    if(out)for(id run in (NSArray *)CTLineGetGlyphRuns(l)) {
      CTRunRef r=(CTRunRef)run;
      CTFontRef f=CFDictionaryGetValue(CTRunGetAttributes(r),kCTFontAttributeName);
      int count=CTRunGetGlyphCount(r);
      CGGlyph g[64];CGPoint xy[64];
      for(int i=0;i<count&&!t.fail;i+=64) {
        int m=MIN(64,count-i);
        CTRunGetGlyphs(r,CFRangeMake(i,m),g),CTRunGetPositions(r,CFRangeMake(i,m),xy);
        FR(j,m) {
          CGAffineTransform tr=CGAffineTransformMake(1./1024,0,0,-1./1024,shift+xy[j].x/1024,y-xy[j].y/1024);
          CGPathRef path=CTFontCreatePathForGlyph(f,g[j],&tr);
          if(path)CGPathApply(path,&t,h_glyph),CGPathRelease(path);
        }
      }
    }
    return CFRelease(l),t.fail?-1:n;
  }
}
