/* Small renderer-level checks, also runnable with ASan/UBSan. */
#include "../src/gl/sgl.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    SGL *g = sgl_create(32, 32, 32, 32, 0, 1);
    int a = sgl_create_vertex_array(g), b = sgl_create_vertex_array(g);
    int buf = sgl_create_buffer(g);
    sgl_vertex_attrib(g, 4, (float[]){.25f, .5f, .75f, 1}, 4);
    sgl_bind_vertex_array(g, a);
    sgl_bind_buffer(g, GL_ARRAY_BUFFER, buf);
    sgl_bind_buffer(g, GL_ELEMENT_ARRAY_BUFFER, buf);
    sgl_vertex_attrib_pointer(g, 2, 2, GL_FLOAT, 0, 8, 0);
    sgl_enable_attrib(g, 2, 1); sgl_attrib_divisor(g, 2, 2);
    sgl_bind_vertex_array(g, b);
    assert(!g->element_buffer && !g->attr[2].enabled && !g->attr[2].divisor);
    assert(g->array_buffer == buf && g->attr[4].generic[0] == .25f);
    sgl_bind_vertex_array(g, a);
    assert(g->element_buffer == buf && g->attr[2].enabled && g->attr[2].divisor == 2);
    sgl_delete_vertex_array(g, a); assert(!g->vertex_array && !g->element_buffer);
    sgl_bind_vertex_array(g, 999); assert(g->error == GL_INVALID_OPERATION); g->error = 0;
    sgl_bind_buffer(g, GL_COPY_READ_BUFFER, buf);
    const unsigned char bytes[] = {1,2,3,4,5,6,7,8};
    sgl_buffer_data(g, GL_COPY_READ_BUFFER, bytes, sizeof bytes, 0);
    unsigned char out[8] = {0};
    sgl_get_buffer_sub_data(g, GL_COPY_READ_BUFFER, 1, out, 3);
    assert(out[0] == 2 && out[2] == 4 && !out[3]);
    sgl_bind_buffer(g, GL_COPY_WRITE_BUFFER, buf);
    sgl_copy_buffer_sub_data(g, GL_COPY_READ_BUFFER, GL_COPY_WRITE_BUFFER, 0, 4, 4);
    sgl_get_buffer_sub_data(g, GL_COPY_WRITE_BUFFER, 0, out, 8);
    assert(!memcmp(out, (unsigned char[]){1,2,3,4,1,2,3,4}, 8));
    sgl_copy_buffer_sub_data(g, GL_COPY_READ_BUFFER, GL_COPY_WRITE_BUFFER, 0, 1, 4);
    assert(g->error == GL_INVALID_VALUE); g->error = 0;
    sgl_get_buffer_sub_data(g, GL_COPY_WRITE_BUFFER, 0x7fffffff, out, 8);
    assert(g->error == GL_INVALID_VALUE); g->error = 0;
    sgl_attrib_divisor(g, -1, 1); assert(g->error == GL_INVALID_VALUE); g->error = 0;
    sgl_draw_arrays_instanced(g, GL_TRIANGLES, 0, 3, -1);
    assert(g->error == GL_INVALID_VALUE); g->error = 0;
    sgl_draw_arrays_instanced(g, GL_TRIANGLES, 0, 3, 0); assert(!g->error);
    GShader *v = glsl_compile("#version 300 es\nlayout(location=3) in vec2 p; void main(){gl_Position=vec4(p, float(gl_VertexID), float(gl_InstanceID));}", 0);
    assert(v->ok && v->version == 300 && v->off_vertexid >= 0 && v->off_instanceid >= 0);
    int found = 0;
    for (int i=0; i<v->nvars; i++) if (!strcmp(v->vars[i].name,"p")) {assert(v->vars[i].location == 3); found = 1;}
    assert(found); glsl_free(v);
    sgl_delete_buffer(g, buf); assert(!g->copy_read_buffer && !g->copy_write_buffer);
    sgl_destroy(g);
    puts("SGL WEBGL2 PASS");
    return 0;
}
