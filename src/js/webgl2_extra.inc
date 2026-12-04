/* Additional WebGL 2 bindings, included into webgl_js.c. */
static int owned_id(JSContext *ctx, GLCtx *c, JSValueConst value, int kind, SGLObjTab *tab)
{
    if(JS_IsNull(value)||JS_IsUndefined(value))return 0;
    GLObj *o=JS_GetOpaque(value,obj_cid);
    if(!o||o->kind!=kind||o->owner!=c||o->id<=0||!sgl_obj(tab,o->id))return -1;
    return o->id;
}
static uint8_t *upload_pixels(JSContext *ctx, GLCtx *c, JSValueConst value, JSValueConst offset, size_t *len, int *valid)
{
    *valid=1;*len=0;
    if(JS_IsNumber(value)) {
        SGLBuffer *b=sgl_obj(&c->g->buffers,c->g->pixel_unpack_buffer);int off=ai(ctx,value);
        if(!b||off<0||off>b->size){sgl_set_error(c->g,GL_INVALID_OPERATION);*valid=0;return NULL;}
        *len=b->size-off;return b->data+off;
    }
    if(c->g->pixel_unpack_buffer){sgl_set_error(c->g,GL_INVALID_OPERATION);*valid=0;return NULL;}
    if(JS_IsNull(value))return NULL;
    size_t bpe;uint8_t *p=get_bytes(ctx,value,len,&bpe);int off=ai(ctx,offset);
    if(!p||off<0||(size_t)off>*len/bpe){sgl_set_error(c->g,GL_INVALID_VALUE);*valid=0;return NULL;}
    *len-=(size_t)off*bpe;return p+(size_t)off*bpe;
}
static JSValue upload2(JSContext *ctx, JSValueConst this_val, int argc, JSValueConst *argv, int sub)
{
    C size_t len;int valid;uint8_t *p=upload_pixels(ctx,c,A(8),A(9),&len,&valid);if(!valid)return JS_UNDEFINED;
    if(sub&&!p&&I(4)>0&&I(5)>0){sgl_set_error(g,GL_INVALID_VALUE);return JS_UNDEFINED;}
    if(!sub && I(5)){sgl_set_error(g,GL_INVALID_VALUE);return JS_UNDEFINED;}
    sgl_tex_upload(g,I(0),I(1),sub?I(6):I(2),sub?I(2):0,sub?I(3):0,0,sub?I(4):I(3),sub?I(5):I(4),1,I(6),I(7),p,len,sub);
    return JS_UNDEFINED;
}
FN(m_texImage3D) {
    C size_t len;int valid;uint8_t *p=upload_pixels(ctx,c,A(9),A(10),&len,&valid);
    if(I(0)!=GL_TEXTURE_3D&&I(0)!=GL_TEXTURE_2D_ARRAY){sgl_set_error(g,GL_INVALID_ENUM);return JS_UNDEFINED;}
    if(I(6)){sgl_set_error(g,GL_INVALID_VALUE);return JS_UNDEFINED;}
    if(valid)sgl_tex_upload(g,I(0),I(1),I(2),0,0,0,I(3),I(4),I(5),I(7),I(8),p,len,0);return JS_UNDEFINED;
}
FN(m_texSubImage3D) {
    C size_t len;int valid;uint8_t *p=upload_pixels(ctx,c,A(10),A(11),&len,&valid);
    if(I(0)!=GL_TEXTURE_3D&&I(0)!=GL_TEXTURE_2D_ARRAY){sgl_set_error(g,GL_INVALID_ENUM);return JS_UNDEFINED;}
    if(valid&&!p&&I(5)>0&&I(6)>0&&I(7)>0){sgl_set_error(g,GL_INVALID_VALUE);return JS_UNDEFINED;}
    if(valid)sgl_tex_upload(g,I(0),I(1),I(8),I(2),I(3),I(4),I(5),I(6),I(7),I(8),I(9),p,len,1);return JS_UNDEFINED;
}
FN(m_texStorage2D) {C if(I(0)!=GL_TEXTURE_2D&&I(0)!=GL_TEXTURE_CUBE_MAP)sgl_set_error(g,GL_INVALID_ENUM);else sgl_tex_storage(g,I(0),I(1),I(2),I(3),I(4),1);return JS_UNDEFINED;}
FN(m_texStorage3D) {C if(I(0)!=GL_TEXTURE_3D&&I(0)!=GL_TEXTURE_2D_ARRAY)sgl_set_error(g,GL_INVALID_ENUM);else sgl_tex_storage(g,I(0),I(1),I(2),I(3),I(4),I(5));return JS_UNDEFINED;}
FN(m_createSampler) {
    C SGLSampler *s=calloc(1,sizeof *s);if(!s)return JS_NULL;
    s->minf=GL_NEAREST_MIPMAP_LINEAR;s->magf=GL_LINEAR;s->wraps=s->wrapt=s->wrapr=GL_REPEAT;s->min_lod=-1000;s->max_lod=1000;
    return wrap_obj(ctx,c,OK_SAMPLER,sgl_create_obj(g,&g->samplers,s));
}
FN(m_bindSampler){C int unit=I(0),id=owned_id(ctx,c,A(1),OK_SAMPLER,&g->samplers);if(unit<0||unit>=SGL_MAX_UNITS)sgl_set_error(g,GL_INVALID_VALUE);else if(id<0)sgl_set_error(g,GL_INVALID_OPERATION);else g->sampler_binding[unit]=id;return JS_UNDEFINED;}
FN(m_isSampler){C return JS_NewBool(ctx,owned_id(ctx,c,A(0),OK_SAMPLER,&g->samplers)>0);}
FN(m_deleteSampler){C int id=owned_id(ctx,c,A(0),OK_SAMPLER,&g->samplers);if(id>0){for(int i=0;i<SGL_MAX_UNITS;i++)if(g->sampler_binding[i]==id)g->sampler_binding[i]=0;free(g->samplers.v[id-1]);g->samplers.v[id-1]=NULL;drop_obj(ctx,c,OK_SAMPLER,id);}return JS_UNDEFINED;}
FN(m_samplerParameter){
    C int id=owned_id(ctx,c,A(0),OK_SAMPLER,&g->samplers),p=I(1),v=I(2);SGLSampler*s=sgl_obj(&g->samplers,id);
    if(!s){sgl_set_error(g,GL_INVALID_OPERATION);return JS_UNDEFINED;}
    switch(p){
    case GL_TEXTURE_MIN_FILTER:if(v!=GL_NEAREST&&v!=GL_LINEAR&&(v<GL_NEAREST_MIPMAP_NEAREST||v>GL_LINEAR_MIPMAP_LINEAR))sgl_set_error(g,GL_INVALID_ENUM);else s->minf=v;break;
    case GL_TEXTURE_MAG_FILTER:if(v!=GL_NEAREST&&v!=GL_LINEAR)sgl_set_error(g,GL_INVALID_ENUM);else s->magf=v;break;
    case GL_TEXTURE_WRAP_S:case GL_TEXTURE_WRAP_T:case GL_TEXTURE_WRAP_R:
        if(v!=GL_REPEAT&&v!=GL_MIRRORED_REPEAT&&v!=GL_CLAMP_TO_EDGE)sgl_set_error(g,GL_INVALID_ENUM);else if(p==GL_TEXTURE_WRAP_S)s->wraps=v;else if(p==GL_TEXTURE_WRAP_T)s->wrapt=v;else s->wrapr=v;break;
    case 0x813A:s->min_lod=F(2);break;case 0x813B:s->max_lod=F(2);break;
    default:sgl_set_error(g,GL_INVALID_ENUM);}
    return JS_UNDEFINED;
}
FN(m_getSamplerParameter){
    C SGLSampler*s=sgl_obj(&g->samplers,owned_id(ctx,c,A(0),OK_SAMPLER,&g->samplers));if(!s){sgl_set_error(g,GL_INVALID_OPERATION);return JS_NULL;}
    switch(I(1)){case GL_TEXTURE_MIN_FILTER:return JS_NewInt32(ctx,s->minf);case GL_TEXTURE_MAG_FILTER:return JS_NewInt32(ctx,s->magf);case GL_TEXTURE_WRAP_S:return JS_NewInt32(ctx,s->wraps);case GL_TEXTURE_WRAP_T:return JS_NewInt32(ctx,s->wrapt);case GL_TEXTURE_WRAP_R:return JS_NewInt32(ctx,s->wrapr);case 0x813A:return JS_NewFloat64(ctx,s->min_lod);case 0x813B:return JS_NewFloat64(ctx,s->max_lod);}
    sgl_set_error(g,GL_INVALID_ENUM);return JS_NULL;
}
FN(m_createQuery){C SGLQuery*q=calloc(1,sizeof*q);return q?wrap_obj(ctx,c,OK_QUERY,sgl_create_obj(g,&g->queries,q)):JS_NULL;}
FN(m_isQuery){C return JS_NewBool(ctx,owned_id(ctx,c,A(0),OK_QUERY,&g->queries)>0);}
FN(m_deleteQuery){C int id=owned_id(ctx,c,A(0),OK_QUERY,&g->queries);if(id>0){if(g->active_query==id||g->active_tf_query==id){sgl_set_error(g,GL_INVALID_OPERATION);return JS_UNDEFINED;}free(g->queries.v[id-1]);g->queries.v[id-1]=NULL;drop_obj(ctx,c,OK_QUERY,id);}return JS_UNDEFINED;}
static int query_target(int target){return target==0x8C2F||target==0x8D6A||target==0x8C88;}
FN(m_beginQuery){
    C int target=I(0),id=owned_id(ctx,c,A(1),OK_QUERY,&g->queries);SGLQuery*q=sgl_obj(&g->queries,id);int*active=target==0x8C88?&g->active_tf_query:&g->active_query;
    if(!query_target(target))sgl_set_error(g,GL_INVALID_ENUM);
    else if(!q||*active||(q->target&&q->target!=target))sgl_set_error(g,GL_INVALID_OPERATION);
    else{q->target=target;q->active=1;q->ready=0;q->start=target==0x8C88?g->feedback_primitives:g->stat_pixels;*active=id;}return JS_UNDEFINED;
}
FN(m_endQuery){C int target=I(0),*active=target==0x8C88?&g->active_tf_query:&g->active_query;SGLQuery*q=sgl_obj(&g->queries,*active);if(!query_target(target))sgl_set_error(g,GL_INVALID_ENUM);else if(!q||q->target!=target)sgl_set_error(g,GL_INVALID_OPERATION);else{q->active=0;q->ready=1;q->result=target==0x8C88?(int)(g->feedback_primitives-q->start):g->stat_pixels>q->start;*active=0;}return JS_UNDEFINED;}
FN(m_getQuery){C int target=I(0);if(!query_target(target)){sgl_set_error(g,GL_INVALID_ENUM);return JS_NULL;}if(I(1)==0x8864){int active=target==0x8C88?g->active_tf_query:g->active_query;SGLQuery*q=sgl_obj(&g->queries,active);return wrap_obj(ctx,c,OK_QUERY,q&&q->target==target?active:0);}sgl_set_error(g,GL_INVALID_ENUM);return JS_NULL;}
FN(m_getQueryParameter){C SGLQuery*q=sgl_obj(&g->queries,owned_id(ctx,c,A(0),OK_QUERY,&g->queries));if(!q||q->active||!q->target){sgl_set_error(g,GL_INVALID_OPERATION);return JS_NULL;}if(I(1)==0x8867)return JS_NewBool(ctx,q->ready);if(I(1)==0x8866)return q->target==0x8C88?JS_NewUint32(ctx,(uint32_t)q->result):JS_NewBool(ctx,q->result);sgl_set_error(g,GL_INVALID_ENUM);return JS_NULL;}
/* The renderer executes synchronously: a valid fence is already signaled. */
FN(m_fenceSync){C if(I(0)!=0x9117){sgl_set_error(g,GL_INVALID_ENUM);return JS_NULL;}if(I(1)){sgl_set_error(g,GL_INVALID_VALUE);return JS_NULL;}void*p=calloc(1,1);return p?wrap_obj(ctx,c,OK_SYNC,sgl_create_obj(g,&g->syncs,p)):JS_NULL;}
FN(m_isSync){C return JS_NewBool(ctx,owned_id(ctx,c,A(0),OK_SYNC,&g->syncs)>0);}
FN(m_deleteSync){C int id=owned_id(ctx,c,A(0),OK_SYNC,&g->syncs);if(id>0){free(g->syncs.v[id-1]);g->syncs.v[id-1]=NULL;drop_obj(ctx,c,OK_SYNC,id);}return JS_UNDEFINED;}
FN(m_clientWaitSync){C int id=owned_id(ctx,c,A(0),OK_SYNC,&g->syncs);if(id<=0){sgl_set_error(g,GL_INVALID_VALUE);return JS_NewInt32(ctx,0x911D);}if((I(1)&~1)||ad(ctx,A(2))!=0){sgl_set_error(g,GL_INVALID_VALUE);return JS_NewInt32(ctx,0x911D);}return JS_NewInt32(ctx,0x911A);}
FN(m_waitSync){C if(owned_id(ctx,c,A(0),OK_SYNC,&g->syncs)<=0)sgl_set_error(g,GL_INVALID_VALUE);else if(I(1)||ad(ctx,A(2))!=-1)sgl_set_error(g,GL_INVALID_VALUE);return JS_UNDEFINED;}
FN(m_getSyncParameter){C if(owned_id(ctx,c,A(0),OK_SYNC,&g->syncs)<=0){sgl_set_error(g,GL_INVALID_VALUE);return JS_NULL;}switch(I(1)){case 0x9112:return JS_NewInt32(ctx,0x9116);case 0x9113:return JS_NewInt32(ctx,0x9117);case 0x9114:return JS_NewInt32(ctx,0x9119);case 0x9115:return JS_NewInt32(ctx,0);}sgl_set_error(g,GL_INVALID_ENUM);return JS_NULL;}
FN(m_drawBuffers){
    C int n;float *values=get_floats(ctx,A(0),&n);if(!values){sgl_set_error(g,GL_INVALID_VALUE);return JS_UNDEFINED;}
    SGLFramebuffer*f=sgl_obj(&g->framebuffers,g->framebuffer);
    if(n<1||n>SGL_MAX_DRAW_BUFFERS||(!f&&n!=1)){sgl_set_error(g,GL_INVALID_VALUE);free(values);return JS_UNDEFINED;}
    for(int i=0;i<n;i++)if(values[i]!=0&&values[i]!=(f?GL_COLOR_ATTACHMENT0+i:GL_BACK)){sgl_set_error(g,GL_INVALID_OPERATION);free(values);return JS_UNDEFINED;}
    if(f){for(int i=0;i<SGL_MAX_DRAW_BUFFERS;i++)f->draw_buffers[i]=i<n?(int)values[i]:0;}else g->default_draw_buffer=(int)values[0];free(values);return JS_UNDEFINED;
}
FN(m_readBuffer){C SGLFramebuffer*f=sgl_obj(&g->framebuffers,g->read_framebuffer);int v=I(0);if(v!=0&&((f&&(v<GL_COLOR_ATTACHMENT0||v>=GL_COLOR_ATTACHMENT0+SGL_MAX_DRAW_BUFFERS))||(!f&&v!=GL_BACK)))sgl_set_error(g,GL_INVALID_OPERATION);else if(f)f->read_buffer=v;else g->default_read_buffer=v;return JS_UNDEFINED;}
FN(m_framebufferTextureLayer){C int fb=framebuffer_target(g,I(0)),draw=g->framebuffer,id=owned_id(ctx,c,A(2),OK_TEXTURE,&g->textures);if(fb<0)return JS_UNDEFINED;if(id<0)sgl_set_error(g,GL_INVALID_OPERATION);else{g->framebuffer=fb;sgl_framebuffer_layer(g,I(1),id,I(3),I(4));g->framebuffer=draw;}return JS_UNDEFINED;}
FN(m_blitFramebuffer){C sgl_blit_framebuffer(g,I(0),I(1),I(2),I(3),I(4),I(5),I(6),I(7),I(8),I(9));return JS_UNDEFINED;}
FN(m_clearBufferfv){C int n;float*v=get_floats(ctx,A(2),&n);int offset=argc>3?I(3):0,need=I(0)==0x1800?4:1;if(!v||offset<0||offset>n||need>n-offset)sgl_set_error(g,GL_INVALID_VALUE);else sgl_clear_buffer(g,I(0),I(1),v+offset);free(v);return JS_UNDEFINED;}
static SGLProgram *owned_program(JSContext*ctx,GLCtx*c,JSValueConst value)
{
    int id=owned_id(ctx,c,value,OK_PROGRAM,&c->g->programs);SGLProgram*p=sgl_obj(&c->g->programs,id);
    if(!p||!p->link_ok){sgl_set_error(c->g,GL_INVALID_OPERATION);return NULL;}return p;
}
static JSValue bind_uniform_buffer(JSContext*ctx,JSValueConst this_val,int argc,JSValueConst*argv,int range)
{
    C int target=I(0),index=I(1),id=owned_id(ctx,c,A(2),OK_BUFFER,&g->buffers),offset=range?I(3):0,size=range?I(4):0;
    if(target!=GL_UNIFORM_BUFFER&&target!=GL_TRANSFORM_FEEDBACK_BUFFER){sgl_set_error(g,GL_INVALID_ENUM);return JS_UNDEFINED;}
    if(target==GL_TRANSFORM_FEEDBACK_BUFFER&&sgl_feedback(g)->active){sgl_set_error(g,GL_INVALID_OPERATION);return JS_UNDEFINED;}
    if(index<0||index>=(target==GL_UNIFORM_BUFFER?SGL_MAX_UBO_BINDINGS:4)){sgl_set_error(g,GL_INVALID_VALUE);return JS_UNDEFINED;}
    if(id<0){sgl_set_error(g,GL_INVALID_OPERATION);return JS_UNDEFINED;}
    SGLBuffer*b=sgl_obj(&g->buffers,id);
    if(range&&id&&(offset<0||offset%(target==GL_UNIFORM_BUFFER?16:4)||size<=0||offset>b->size||size>b->size-offset)){sgl_set_error(g,GL_INVALID_VALUE);return JS_UNDEFINED;}
    if(target==GL_UNIFORM_BUFFER){g->uniform_bindings[index]=(SGLBufferRange){id,id?offset:0,id?size:0};g->uniform_buffer=id;}
    else{sgl_feedback(g)->ranges[index]=(SGLBufferRange){id,id?offset:0,id?size:0};g->feedback_buffer=id;}return JS_UNDEFINED;
}
FN(m_bindBufferBase){return bind_uniform_buffer(ctx,this_val,argc,argv,0);}
FN(m_bindBufferRange){return bind_uniform_buffer(ctx,this_val,argc,argv,1);}
FN(m_getIndexedParameter){
    C int index=I(1),target=I(0),feedback=target==0x8C8F||target==0x8C84||target==0x8C85;
    if(index<0||index>=(feedback?4:SGL_MAX_UBO_BINDINGS)){sgl_set_error(g,GL_INVALID_VALUE);return JS_NULL;}
    SGLBufferRange*r=feedback?&sgl_feedback(g)->ranges[index]:&g->uniform_bindings[index];SGLBuffer*b=sgl_obj(&g->buffers,r->buffer);
    switch(I(0)){case 0x8C8F:case 0x8A28:return wrap_obj(ctx,c,OK_BUFFER,r->buffer);case 0x8C84:case 0x8A29:return JS_NewInt32(ctx,r->offset);case 0x8C85:case 0x8A2A:return JS_NewInt32(ctx,r->size?r->size:b?b->size:0);}
    sgl_set_error(g,GL_INVALID_ENUM);return JS_NULL;
}
FN(m_getUniformIndices){
    C SGLProgram*p=owned_program(ctx,c,A(0));if(!p)return JS_NULL;
    JSValue length=JS_GetPropertyStr(ctx,A(1),"length");int n=ai(ctx,length);JS_FreeValue(ctx,length);if(n<0||n>4096){sgl_set_error(g,GL_INVALID_VALUE);return JS_NULL;}
    JSValue result=JS_NewArray(ctx);
    for(int i=0;i<n;i++){JSValue name=JS_GetPropertyUint32(ctx,A(1),i);const char*s=JS_ToCString(ctx,name);int found=-1;
        if(s)for(int j=0;j<p->nunis;j++){char array[64];snprintf(array,sizeof array,"%s[0]",p->unis[j].name);if(!strcmp(p->unis[j].name,s)||(p->unis[j].count>1&&!strcmp(array,s)))found=j;}
        JS_FreeCString(ctx,s);JS_FreeValue(ctx,name);JS_SetPropertyUint32(ctx,result,i,JS_NewUint32(ctx,(uint32_t)found));
    }return result;
}
FN(m_getActiveUniforms){
    C SGLProgram*p=owned_program(ctx,c,A(0));if(!p)return JS_NULL;
    int count;float*indices=get_floats(ctx,A(1),&count);if(!indices){sgl_set_error(g,GL_INVALID_VALUE);return JS_NULL;}
    JSValue result=JS_NewArray(ctx);for(int i=0;i<count;i++){
        int j=(int)indices[i];if(j<0||j>=p->nunis){sgl_set_error(g,GL_INVALID_VALUE);JS_FreeValue(ctx,result);free(indices);return JS_NULL;}
        SGLUniform*u=&p->unis[j];int value;
        switch(I(2)){case 0x8A37:value=u->gltype;break;case 0x8A38:value=u->count;break;case 0x8A3A:value=u->block;break;case 0x8A3B:value=u->byte_offset;break;case 0x8A3C:value=u->array_stride;break;case 0x8A3D:value=u->matrix_stride;break;case 0x8A3E:value=0;break;default:sgl_set_error(g,GL_INVALID_ENUM);JS_FreeValue(ctx,result);free(indices);return JS_NULL;}
        JS_SetPropertyUint32(ctx,result,i,I(2)==0x8A3E?JS_NewBool(ctx,value):JS_NewInt32(ctx,value));
    }free(indices);return result;
}
FN(m_getUniformBlockIndex){C SGLProgram*p=owned_program(ctx,c,A(0));const char*s=JS_ToCString(ctx,A(1));int found=-1;if(p&&s)for(int i=0;i<p->nblocks;i++)if(!strcmp(p->blocks[i].name,s))found=i;JS_FreeCString(ctx,s);return JS_NewUint32(ctx,(uint32_t)found);}
static SGLUniformBlock *uniform_block(JSContext*ctx,GLCtx*c,JSValueConst program,JSValueConst index,SGLProgram **out)
{
    SGLProgram*p=owned_program(ctx,c,program);if(!p)return NULL;int i=ai(ctx,index);
    if(i<0||i>=p->nblocks){sgl_set_error(c->g,GL_INVALID_VALUE);return NULL;}if(out)*out=p;return &p->blocks[i];
}
FN(m_getActiveUniformBlockName){C SGLUniformBlock*b=uniform_block(ctx,c,A(0),A(1),NULL);return b?JS_NewString(ctx,b->name):JS_NULL;}
FN(m_getActiveUniformBlockParameter){
    C SGLProgram*p;SGLUniformBlock*b=uniform_block(ctx,c,A(0),A(1),&p);if(!b)return JS_NULL;int index=I(1);
    switch(I(2)){case 0x8A3F:return JS_NewInt32(ctx,b->binding);case 0x8A40:return JS_NewInt32(ctx,b->size);case 0x8A44:return JS_NewBool(ctx,b->vs);case 0x8A46:return JS_NewBool(ctx,b->fs);case 0x8A42:case 0x8A43:{
        int ids[512],count=0;for(int i=0;i<p->nunis;i++)if(p->unis[i].block==index){if(count>=512){sgl_set_error(g,GL_INVALID_OPERATION);return JS_NULL;}ids[count++]=i;}
        if(I(2)==0x8A42)return JS_NewInt32(ctx,count);
        JSValue ab=JS_NewArrayBufferCopy(ctx,(uint8_t*)ids,count*4),result=new_ta(ctx,ab,JS_TYPED_ARRAY_UINT32);JS_FreeValue(ctx,ab);return result;
    }}sgl_set_error(g,GL_INVALID_ENUM);return JS_NULL;
}
FN(m_uniformBlockBinding){C SGLUniformBlock*b=uniform_block(ctx,c,A(0),A(1),NULL);int binding=I(2);if(binding<0||binding>=SGL_MAX_UBO_BINDINGS)sgl_set_error(g,GL_INVALID_VALUE);else if(b)b->binding=binding;return JS_UNDEFINED;}
FN(m_createTransformFeedback){C SGLTransformFeedback*f=calloc(1,sizeof*f);return f?wrap_obj(ctx,c,OK_FEEDBACK,sgl_create_obj(g,&g->feedbacks,f)):JS_NULL;}
FN(m_isTransformFeedback){C return JS_NewBool(ctx,owned_id(ctx,c,A(0),OK_FEEDBACK,&g->feedbacks)>0);}
FN(m_deleteTransformFeedback){C int id=owned_id(ctx,c,A(0),OK_FEEDBACK,&g->feedbacks);SGLTransformFeedback*f=sgl_obj(&g->feedbacks,id);if(f){if(f->active){sgl_set_error(g,GL_INVALID_OPERATION);return JS_UNDEFINED;}if(g->feedback_binding==id)g->feedback_binding=0;free(f);g->feedbacks.v[id-1]=NULL;drop_obj(ctx,c,OK_FEEDBACK,id);}return JS_UNDEFINED;}
FN(m_bindTransformFeedback){C int id=owned_id(ctx,c,A(1),OK_FEEDBACK,&g->feedbacks);if(I(0)!=0x8E22)sgl_set_error(g,GL_INVALID_ENUM);else if(id<0||(sgl_feedback(g)->active&&!sgl_feedback(g)->paused))sgl_set_error(g,GL_INVALID_OPERATION);else g->feedback_binding=id;return JS_UNDEFINED;}
FN(m_transformFeedbackVaryings){
    C int id=owned_id(ctx,c,A(0),OK_PROGRAM,&g->programs),mode=I(2);SGLProgram*p=sgl_obj(&g->programs,id);
    if(!p){sgl_set_error(g,GL_INVALID_OPERATION);return JS_UNDEFINED;}
    if(sgl_feedback(g)->active&&sgl_feedback(g)->program==id){sgl_set_error(g,GL_INVALID_OPERATION);return JS_UNDEFINED;}
    if(mode!=0x8C8C&&mode!=0x8C8D){sgl_set_error(g,GL_INVALID_ENUM);return JS_UNDEFINED;}
    JSValue length=JS_GetPropertyStr(ctx,A(1),"length");int count=ai(ctx,length);JS_FreeValue(ctx,length);
    if(count<0||count>64||(mode==0x8C8D&&count>4)){sgl_set_error(g,GL_INVALID_VALUE);return JS_UNDEFINED;}
    char*names[64]={0};int valid=1;
    for(int i=0;i<count;i++){JSValue value=JS_GetPropertyUint32(ctx,A(1),i);const char*s=JS_ToCString(ctx,value);if(!s||strlen(s)>47)valid=0;else names[i]=strdup(s);JS_FreeCString(ctx,s);JS_FreeValue(ctx,value);if(!names[i])valid=0;}
    if(!valid){for(int i=0;i<count;i++)free(names[i]);sgl_set_error(g,GL_INVALID_VALUE);return JS_UNDEFINED;}
    for(int i=0;i<64;i++){free(p->feedback_names[i]);p->feedback_names[i]=names[i];}p->feedback_pending_count=count;p->feedback_pending_mode=mode;return JS_UNDEFINED;
}
FN(m_getTransformFeedbackVarying){C SGLProgram*p=owned_program(ctx,c,A(0));int index=I(1);if(!p)return JS_NULL;if(index<0||index>=p->feedback_count){sgl_set_error(g,GL_INVALID_VALUE);return JS_NULL;}SGLFeedbackVarying*v=&p->feedback[index];JSValue result=JS_NewObject(ctx);JS_SetPropertyStr(ctx,result,"name",JS_NewString(ctx,v->name));JS_SetPropertyStr(ctx,result,"type",JS_NewInt32(ctx,v->type));JS_SetPropertyStr(ctx,result,"size",JS_NewInt32(ctx,v->count));return result;}
FN(m_beginTransformFeedback){
    C SGLTransformFeedback*f=sgl_feedback(g);SGLProgram*p=sgl_obj(&g->programs,g->program);int mode=I(0);
    if(mode!=GL_POINTS&&mode!=GL_LINES&&mode!=GL_TRIANGLES){sgl_set_error(g,GL_INVALID_ENUM);return JS_UNDEFINED;}
    if(f->active||!p||!p->link_ok||!p->feedback_count){sgl_set_error(g,GL_INVALID_OPERATION);return JS_UNDEFINED;}
    int bindings=p->feedback_mode==0x8C8D?p->feedback_count:1;
    for(int i=0;i<bindings;i++)if(!sgl_obj(&g->buffers,f->ranges[i].buffer)){sgl_set_error(g,GL_INVALID_OPERATION);return JS_UNDEFINED;}
    f->active=1;f->paused=0;f->mode=mode;f->program=g->program;memset(f->cursor,0,sizeof f->cursor);return JS_UNDEFINED;
}
FN(m_endTransformFeedback){C SGLTransformFeedback*f=sgl_feedback(g);if(!f->active)sgl_set_error(g,GL_INVALID_OPERATION);else f->active=f->paused=0;return JS_UNDEFINED;}
FN(m_pauseTransformFeedback){C SGLTransformFeedback*f=sgl_feedback(g);if(!f->active||f->paused)sgl_set_error(g,GL_INVALID_OPERATION);else f->paused=1;return JS_UNDEFINED;}
FN(m_resumeTransformFeedback){C SGLTransformFeedback*f=sgl_feedback(g);if(!f->active||!f->paused||f->program!=g->program)sgl_set_error(g,GL_INVALID_OPERATION);else f->paused=0;return JS_UNDEFINED;}
