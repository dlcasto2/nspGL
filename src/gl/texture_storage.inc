/* Texture allocation/upload helpers. Pixel storage is normalized RGBA8. */
static uint32_t **level_ptr(SGLTexture *t, int target, int level)
{
    int face = target >= GL_TEXTURE_CUBE_MAP_POSITIVE_X && target < GL_TEXTURE_CUBE_MAP_POSITIVE_X + 6 ? target - GL_TEXTURE_CUBE_MAP_POSITIVE_X : 0;
    if (level) return &t->mip[level].px[face];
    return t->target == GL_TEXTURE_CUBE_MAP ? &t->face[face] : &t->px;
}
static void level_dims(SGLTexture *t, int level, int *w, int *h, int *d)
{
    if (level) { *w = t->mip[level].w; *h = t->mip[level].h; *d = t->mip[level].d; }
    else { *w = t->target == GL_TEXTURE_CUBE_MAP ? t->fw : t->w; *h = t->target == GL_TEXTURE_CUBE_MAP ? t->fh : t->h; *d = t->d; }
}
static int upload_format(int fmt, int type)
{
    if (fmt != GL_RED && fmt != GL_RG && fmt != GL_RGB && fmt != GL_RGBA && fmt != GL_ALPHA && fmt != GL_LUMINANCE && fmt != GL_LUMINANCE_ALPHA) return 0;
    return type == GL_UNSIGNED_BYTE || type == GL_FLOAT || type == GL_HALF_FLOAT || type == GL_HALF_FLOAT_OES ||
        (fmt == GL_RGB && type == GL_UNSIGNED_SHORT_5_6_5) ||
        (fmt == GL_RGBA && (type == GL_UNSIGNED_SHORT_4_4_4_4 || type == GL_UNSIGNED_SHORT_5_5_5_1));
}
void sgl_tex_upload(SGL *g, int target, int level, int ifmt, int x, int y, int z, int w, int h, int d,
                    int fmt, int type, const void *data, size_t len, int sub)
{
    SGLTexture *t = sgl_bound_texture(g, target);
    if (!t) return;
    if (target == GL_TEXTURE_CUBE_MAP) { sgl_set_error(g, GL_INVALID_ENUM); return; }
    if (level < 0 || level >= SGL_MAX_LEVELS || w < 0 || h < 0 || d < 0 || w > 2048 || h > 2048 || d > 2048) { sgl_set_error(g, GL_INVALID_VALUE); return; }
    if (!upload_format(fmt, type)) { sgl_set_error(g, GL_INVALID_ENUM); return; }
    int tw, th, td; level_dims(t, level, &tw, &th, &td);
    if (sub && (x < 0 || y < 0 || z < 0 || x > tw || w > tw-x || y > th || h > th-y || z > td || d > td-z)) { sgl_set_error(g, GL_INVALID_VALUE); return; }
    if (!sub && t->immutable) { sgl_set_error(g, GL_INVALID_OPERATION); return; }
    size_t count = (size_t)w * h * d;
    if (count > 4u*1024u*1024u) { sgl_set_error(g, 0x505); return; }
    int bpp = fmt_bpp(fmt, type), row = g->unpack_row_length ? g->unpack_row_length : w;
    int image_h = g->unpack_image_height ? g->unpack_image_height : h;
    if((size_t)row>((size_t)-1-g->unpack_align+1)/(size_t)bpp){sgl_set_error(g,GL_INVALID_OPERATION);return;}
    size_t stride = ((size_t)row * bpp + g->unpack_align-1) / g->unpack_align * g->unpack_align;
    if(stride&&(size_t)image_h>(size_t)-1/stride){sgl_set_error(g,GL_INVALID_OPERATION);return;}
    size_t image = stride * image_h;
    size_t start=0,need=0;
#define ADD_SIZE(out,n,unit) do {size_t nn=(size_t)(n),uu=(size_t)(unit);if(uu && nn>((size_t)-1-(out))/uu){sgl_set_error(g,GL_INVALID_OPERATION);return;}(out)+=nn*uu;}while(0)
    ADD_SIZE(start,g->unpack_skip_images,image);ADD_SIZE(start,g->unpack_skip_rows,stride);ADD_SIZE(start,g->unpack_skip_pixels,bpp);
    if(count){need=start;ADD_SIZE(need,d-1,image);ADD_SIZE(need,h-1,stride);ADD_SIZE(need,w,bpp);}
#undef ADD_SIZE
    if (data && need > len) { sgl_set_error(g, GL_INVALID_OPERATION); return; }
    uint32_t **pp = level_ptr(t, target, level);
    if (!sub) {
        uint32_t *pixels = calloc(count ? count : 1, 4);
        if (!pixels) { sgl_set_error(g, 0x505); return; }
        free(*pp); *pp = pixels; tw = w; th = h; td = d;
        if (level) { t->mip[level].w=w; t->mip[level].h=h; t->mip[level].d=d; }
        else if (t->target == GL_TEXTURE_CUBE_MAP) { t->fw=w; t->fh=h; t->d=1; }
        else { t->w=w; t->h=h; t->d=d; }
        t->internal_format=ifmt; x=y=z=0;
    }
    if (!data || !count) return;
    if (!*pp) { sgl_set_error(g, GL_INVALID_OPERATION); return; }
    const uint8_t *src = (const uint8_t *)data + start;
    for (int k=0; k<d; k++) for (int j=0; j<h; j++) {
        int sy = g->unpack_flip_y ? h-1-j : j;
        const uint8_t *s = src + (size_t)k*image + (size_t)sy*stride;
        uint32_t *out = *pp + ((size_t)(z+k)*th + y+j)*tw + x;
        if(fmt==GL_RGBA&&type==GL_UNSIGNED_BYTE&&!g->unpack_premul){memcpy(out,s,(size_t)w*4);continue;}
        for (int i=0; i<w; i++) { uint32_t p=conv_px(s+(size_t)i*bpp,fmt,type); out[i]=g->unpack_premul ? premul(p) : p; }
    }
}
void sgl_tex_image(SGL *g, int target, int level, int ifmt, int w, int h, int fmt, int type, const void *data)
{ sgl_tex_upload(g,target,level,ifmt,0,0,0,w,h,1,fmt,type,data,(size_t)-1,0); }
void sgl_tex_sub_image(SGL *g, int target, int level, int x, int y, int w, int h, int fmt, int type, const void *data)
{ sgl_tex_upload(g,target,level,fmt,x,y,0,w,h,1,fmt,type,data,(size_t)-1,1); }
void sgl_tex_image_rgba(SGL *g, int target, int level, int w, int h, const uint8_t *rgba, int fmt)
{
    if (w < 0 || h < 0 || w > 2048 || h > 2048) { sgl_set_error(g, GL_INVALID_VALUE); return; }
    if (!upload_format(fmt, GL_UNSIGNED_BYTE)) { sgl_set_error(g, GL_INVALID_ENUM); return; }
    size_t count = (size_t)w * h;
    uint8_t *converted = NULL;
    if (rgba && fmt != GL_RGBA) {
        converted = malloc(count ? count * 4 : 4);
        if (!converted) { sgl_set_error(g, 0x505); return; }
        for (size_t i = 0; i < count; i++) {
            const uint8_t *src = rgba + i * 4;
            uint8_t *dst = converted + i * 4;
            dst[0] = src[0]; dst[1] = src[1]; dst[2] = src[2]; dst[3] = src[3];
            switch (fmt) {
            case GL_RGB: dst[3] = 255; break;
            case GL_LUMINANCE: dst[1] = dst[2] = src[0]; dst[3] = 255; break;
            case GL_LUMINANCE_ALPHA: dst[1] = dst[2] = src[0]; break;
            case GL_ALPHA: dst[0] = dst[1] = dst[2] = 0; break;
            case GL_RED: dst[1] = dst[2] = 0; dst[3] = 255; break;
            case GL_RG: dst[2] = 0; dst[3] = 255; break;
            }
        }
        rgba = converted;
    }
    /* Normalize image channels before the generic flip/premultiplication step. */
    int al=g->unpack_align; g->unpack_align=1;
    sgl_tex_upload(g,target,level,fmt,0,0,0,w,h,1,GL_RGBA,GL_UNSIGNED_BYTE,rgba,count*4,0);
    g->unpack_align=al;
    free(converted);
}
void sgl_tex_storage(SGL *g, int target, int levels, int fmt, int w, int h, int d)
{
    SGLTexture *t=sgl_bound_texture(g,target); if (!t) return;
    if (target != GL_TEXTURE_2D && target != GL_TEXTURE_CUBE_MAP && target != GL_TEXTURE_3D && target != GL_TEXTURE_2D_ARRAY) { sgl_set_error(g,GL_INVALID_ENUM); return; }
    if (t->immutable) { sgl_set_error(g,GL_INVALID_OPERATION); return; }
    if (fmt != GL_R8 && fmt != GL_RG8 && fmt != GL_RGB8 && fmt != GL_RGBA8) { sgl_set_error(g,GL_INVALID_ENUM); return; }
    int maxdim=w>h?w:h; if (target==GL_TEXTURE_3D && d>maxdim) maxdim=d;
    int maxlevels=1; while(maxdim>1) {maxlevels++;maxdim>>=1;}
    if (w<1 || h<1 || d<1 || levels<1 || levels>maxlevels || levels>SGL_MAX_LEVELS || (target==GL_TEXTURE_CUBE_MAP && w!=h)) {sgl_set_error(g,GL_INVALID_VALUE);return;}
    int faces=target==GL_TEXTURE_CUBE_MAP ? 6 : 1;
    for(int l=0;l<levels;l++) {
        for(int f=0;f<faces;f++) {
            int prior=g->error;g->error=0;
            sgl_tex_upload(g,faces==6?GL_TEXTURE_CUBE_MAP_POSITIVE_X+f:target,l,fmt,0,0,0,w,h,d,GL_RGBA,GL_UNSIGNED_BYTE,NULL,0,0);
            int failure=g->error;g->error=prior?prior:failure;if(failure)return;
        }
        if(w>1)w>>=1;if(h>1)h>>=1;if(target==GL_TEXTURE_3D && d>1)d>>=1;
    }
    t->immutable=1;t->immutable_levels=levels;
}
void sgl_generate_mipmap(SGL *g, int target)
{
    SGLTexture *t=sgl_bound_texture(g,target); if(!t)return;
    if(t->base_level>=SGL_MAX_LEVELS){sgl_set_error(g,GL_INVALID_OPERATION);return;}
    int w,h,d;level_dims(t,t->base_level,&w,&h,&d);
    if(w<1||h<1||d<1||t->base_level>=SGL_MAX_LEVELS){sgl_set_error(g,GL_INVALID_OPERATION);return;}
    int faces=target==GL_TEXTURE_CUBE_MAP?6:1;
    for(int l=t->base_level+1; l<SGL_MAX_LEVELS && l<=t->max_level && (w>1||h>1||(target==GL_TEXTURE_3D&&d>1));l++) {
        if(t->immutable && l>=t->immutable_levels)break;
        int nw=w>1?w/2:1,nh=h>1?h/2:1,nd=target==GL_TEXTURE_3D&&d>1?d/2:d;
        for(int f=0;f<faces;f++) {
            int face=faces==6?GL_TEXTURE_CUBE_MAP_POSITIVE_X+f:target;
            uint32_t *src=*level_ptr(t,face,l-1);
            if(!src){sgl_set_error(g,GL_INVALID_OPERATION);return;}
            uint32_t *dst=calloc((size_t)nw*nh*nd,4);
            if(!dst){sgl_set_error(g,0x505);return;}
            for(int k=0;k<nd;k++)for(int j=0;j<nh;j++)for(int i=0;i<nw;i++) {
                unsigned sum[4]={0}; int n=0;
                int zk=target==GL_TEXTURE_3D?k*2:k;
                for(int dz=0;dz<(target==GL_TEXTURE_3D&&d>1?2:1);dz++)for(int dy=0;dy<(h>1?2:1);dy++)for(int dx=0;dx<(w>1?2:1);dx++) {
                    uint32_t p=src[((size_t)(zk+dz)*h+j*2+dy)*w+i*2+dx];
                    for(int c=0;c<4;c++)sum[c]+=(p>>(c*8))&255;n++;
                }
                dst[((size_t)k*nh+j)*nw+i]=pack(sum[0]/n,sum[1]/n,sum[2]/n,sum[3]/n);
            }
            uint32_t **pp=level_ptr(t,face,l);free(*pp);*pp=dst;
        }
        t->mip[l].w=nw;t->mip[l].h=nh;t->mip[l].d=nd;w=nw;h=nh;d=nd;
    }
}

