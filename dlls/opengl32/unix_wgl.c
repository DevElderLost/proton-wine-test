/* Window-specific OpenGL functions implementation.
 *
 * Copyright (c) 1999 Lionel Ulmer
 * Copyright (c) 2005 Raphael Junqueira
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA 02110-1301, USA
 */

#if 0
#pragma makedep unix
#endif

#include "config.h"

#include <stdarg.h>
#include <stdlib.h>
#include <assert.h>

#include <pthread.h>

#include <fcntl.h>
#include <unistd.h>

#include "ntstatus.h"
#include "windef.h"
#include "winbase.h"
#include "winreg.h"
#include "ntuser.h"

#include "unixlib.h"
#include "unix_private.h"

#include "wine/debug.h"
#include "wine/rbtree.h"
#include "wine/vulkan_driver.h"

WINE_DEFAULT_DEBUG_CHANNEL(opengl);

static const BOOL is_win64 = (sizeof(void *) > sizeof(int));

static BOOL is_wow64(void)
{
    return !!NtCurrentTeb()->WowTebOffset;
}

static void pop_default_fbo_buffers( TEB *teb );

static UINT64 call_gl_debug_message_callback;
<<<<<<< HEAD
=======
pthread_mutex_t wgl_lock = PTHREAD_MUTEX_INITIALIZER;

/* handle management */

enum wgl_handle_type
{
    HANDLE_PBUFFER = 0 << 12,
    HANDLE_CONTEXT = 1 << 12,
    HANDLE_GLSYNC = 2 << 12,
    HANDLE_TYPE_MASK = 15 << 12,
};

/* context state management */

struct pixel_mode_state
{
    GLenum read_buffer;
};

struct light_model_state
{
    GLfloat ambient[4];
    GLint two_side;
};

struct lighting_state
{
    struct light_model_state model;
    GLenum shade_model;
};

struct depth_buffer_state
{
    GLenum depth_func;
};

struct viewport_state
{
    GLint x;
    GLint y;
    GLsizei w;
    GLsizei h;
};

struct enable_state
{
    GLboolean cull_face;
    GLboolean depth_test;
    GLboolean dither;
    GLboolean fog;
    GLboolean lighting;
    GLboolean normalize;
};

#define MAX_DRAW_BUFFERS 16

struct color_buffer_state
{
    GLfloat clear_color[4];
    GLenum  draw_buffers[MAX_DRAW_BUFFERS];
};

struct hint_state
{
    GLenum perspective_correction;
    GLenum point_smooth;
    GLenum line_smooth;
    GLenum polygon_smooth;
    GLenum fog;
    GLenum multisample_nv;
};

struct buffers
{
    unsigned int ref;
    struct rb_tree map;
    struct vk_device *vk_device;
};

struct context
{
    struct wgl_context base;

    HDC hdc;                       /* context creation DC */
    HGLRC share;                   /* context to be shared with */
    int *attribs;                  /* creation attributes */
    DWORD tid;                     /* thread that the context is current in */
    int major_version;             /* major GL version */
    int minor_version;             /* minor GL version */
    UINT64 debug_callback;         /* client pointer */
    UINT64 debug_user;             /* client pointer */
    GLubyte *extensions;           /* extension string */
    char *wow64_version;           /* wow64 GL version override */
    struct buffers *buffers;       /* wow64 buffers map */
    const char **extension_array;  /* array of supported extensions */
    size_t extension_count;        /* size of supported extensions */
    BOOL use_pinned_memory;        /* use GL_AMD_pinned_memory to emulate persistent maps */
    BOOL has_been_current;         /* was current at least once and thus has drawable-specific defaults initialized */

    /* semi-stub state tracker for wglCopyContext */
    GLbitfield used;                            /* context state used bits */
    struct pixel_mode_state pixel_mode;         /* GL_PIXEL_MODE_BIT */
    struct lighting_state lighting;             /* GL_LIGHTING_BIT */
    struct depth_buffer_state depth_buffer;     /* GL_DEPTH_BUFFER_BIT */
    struct viewport_state viewport;             /* GL_VIEWPORT_BIT */
    struct enable_state enable;                 /* GL_ENABLE_BIT */
    struct color_buffer_state color_buffer;     /* GL_COLOR_BUFFER_BIT */
    struct hint_state hint;                     /* GL_HINT_BIT */
    GLuint draw_fbo;                            /* currently bound draw FBO name */
    GLuint read_fbo;                            /* currently bound read FBO name */
    GLboolean has_viewport;                     /* whether viewport has been initialized */
};
>>>>>>> 6ebd709 (proton_11.0-3 (GameNative fork))

struct buffer
{
    struct rb_entry entry;
    GLuint name;
    size_t size;
    void *host_ptr;
    void *map_ptr;
    size_t copy_length;
    void *vm_ptr;
    SIZE_T vm_size;
    BOOL pinned;

    /* members of Vulkan-backed buffer storages */
    struct vk_device *vk_device;
    VkDeviceMemory vk_memory;
    GLuint gl_memory;
};

struct vk_device
{
    struct rb_entry entry;
    VkDevice vk_device;
    GUID uuid;
    VkPhysicalDeviceMemoryProperties memory_properties;

    PFN_vkAllocateMemory p_vkAllocateMemory;
    PFN_vkDestroyDevice p_vkDestroyDevice;
    PFN_vkFlushMappedMemoryRanges p_vkFlushMappedMemoryRanges;
    PFN_vkFreeMemory p_vkFreeMemory;
    PFN_vkGetMemoryFdKHR p_vkGetMemoryFdKHR;
    PFN_vkMapMemory2KHR p_vkMapMemory2KHR;
    PFN_vkUnmapMemory2KHR p_vkUnmapMemory2KHR;
};

static ULONG_PTR zero_bits;

static const struct vulkan_funcs *vk_funcs;
static VkInstance vk_instance;
static PFN_vkDestroyInstance p_vkDestroyInstance;

static int vk_device_cmp( const void *key, const struct rb_entry *entry )
{
    struct vk_device *vk_device = RB_ENTRY_VALUE( entry, struct vk_device, entry );
    return memcmp( key, &vk_device->uuid, sizeof(vk_device->uuid) );
}

struct rb_tree vk_devices = { vk_device_cmp };

static void opengl_client_context_init( HGLRC client_context, struct opengl_context *context, const struct opengl_funcs *funcs )
{
    struct opengl_client_context *client = opengl_client_context_from_client( client_context );
    client->unix_handle = (UINT_PTR)context;
    client->unix_funcs = (UINT_PTR)funcs;
    client->root_context = (UINT_PTR)context->root_context;
    client->attrs = context->attrs;
}

/* the current context is assumed valid and doesn't need locking */
static struct opengl_context *get_current_context( TEB *teb, struct opengl_drawable **draw, struct opengl_drawable **read,
                                                   struct opengl_client_context **client )
{
    struct opengl_context *context;

    if (!(context = teb->glContext)) return NULL;
    if (draw) *draw = context->draw;
    if (read) *read = context->read;
<<<<<<< HEAD
    if (client && !(*client = opengl_client_context_from_client( context->client_context ))) return NULL;
    return context;
=======
    return context_from_wgl_context( context );
}

static inline HANDLE next_handle( struct wgl_handle *ptr, enum wgl_handle_type type )
{
    WORD generation = HIWORD( ptr->handle ) + 1;
    if (!generation) generation++;
    ptr->handle = MAKELONG( ptr - wgl_handles, generation ) | type;
    return ULongToHandle( ptr->handle );
}

static struct wgl_handle *get_handle_ptr( HANDLE handle )
{
    unsigned int index = LOWORD( handle ) & ~HANDLE_TYPE_MASK;

    if (index < handle_count && ULongToHandle(wgl_handles[index].handle) == handle)
        return &wgl_handles[index];

    RtlSetLastWin32Error( ERROR_INVALID_HANDLE );
    return NULL;
}

struct context_attribute_desc
{
    GLenum name;
    GLbitfield bit;
    unsigned short offset;
    unsigned short size;
};

static struct context_attribute_desc context_attributes[] =
{
#define CONTEXT_ATTRIBUTE_DESC(bit, name, field) { name, bit, offsetof(struct context, field), sizeof(((struct context *)0)->field) }
    CONTEXT_ATTRIBUTE_DESC( GL_COLOR_BUFFER_BIT, GL_COLOR_CLEAR_VALUE, color_buffer.clear_color ),
    CONTEXT_ATTRIBUTE_DESC( GL_DEPTH_BUFFER_BIT, GL_DEPTH_FUNC, depth_buffer.depth_func ),
    CONTEXT_ATTRIBUTE_DESC( GL_ENABLE_BIT, GL_CULL_FACE, enable.cull_face ),
    CONTEXT_ATTRIBUTE_DESC( GL_ENABLE_BIT, GL_DEPTH_TEST, enable.depth_test ),
    CONTEXT_ATTRIBUTE_DESC( GL_ENABLE_BIT, GL_DITHER, enable.dither ),
    CONTEXT_ATTRIBUTE_DESC( GL_ENABLE_BIT, GL_FOG, enable.fog ),
    CONTEXT_ATTRIBUTE_DESC( GL_ENABLE_BIT, GL_LIGHTING, enable.lighting ),
    CONTEXT_ATTRIBUTE_DESC( GL_ENABLE_BIT, GL_NORMALIZE, enable.normalize ),
    CONTEXT_ATTRIBUTE_DESC( GL_HINT_BIT, GL_PERSPECTIVE_CORRECTION_HINT, hint.perspective_correction ),
    CONTEXT_ATTRIBUTE_DESC( GL_HINT_BIT, GL_POINT_SMOOTH_HINT, hint.point_smooth ),
    CONTEXT_ATTRIBUTE_DESC( GL_HINT_BIT, GL_LINE_SMOOTH_HINT, hint.line_smooth ),
    CONTEXT_ATTRIBUTE_DESC( GL_HINT_BIT, GL_POLYGON_SMOOTH_HINT, hint.polygon_smooth ),
    CONTEXT_ATTRIBUTE_DESC( GL_HINT_BIT, GL_FOG_HINT, hint.fog ),
    CONTEXT_ATTRIBUTE_DESC( GL_HINT_BIT, GL_MULTISAMPLE_FILTER_HINT_NV, hint.multisample_nv ),
    CONTEXT_ATTRIBUTE_DESC( GL_LIGHTING_BIT, GL_LIGHT_MODEL_AMBIENT, lighting.model.ambient ),
    CONTEXT_ATTRIBUTE_DESC( GL_LIGHTING_BIT, GL_LIGHT_MODEL_TWO_SIDE, lighting.model.two_side ),
    CONTEXT_ATTRIBUTE_DESC( GL_LIGHTING_BIT, GL_SHADE_MODEL, lighting.shade_model ),
    CONTEXT_ATTRIBUTE_DESC( GL_VIEWPORT_BIT, GL_VIEWPORT, viewport ),
#undef CONTEXT_ATTRIBUTE_DESC
};

static int compare_context_attributes( const void *v1, const void *v2 )
{
    const struct context_attribute_desc *a1 = v1, *a2 = v2;

    assert( a1->name != a2->name );
    return (int)a1->name - (int)a2->name;
};

static const struct context_attribute_desc *find_context_attribute( GLenum name )
{
    unsigned int l = 0, r = ARRAY_SIZE(context_attributes), m;

    while (l < r)
    {
        m = (l + r) /2;
        if (context_attributes[m].name == name) return &context_attributes[m];
        if (name < context_attributes[m].name) r = m;
        else                                   l = m + 1;
    }
    return NULL;
}

BOOL is_wine_reserved_texture( TEB *teb, GLuint tex )
{
    struct context *ctx;
    unsigned int i;

    if (!(ctx = get_current_context( teb, NULL, NULL ))) return FALSE;

    assert( ctx->base.share );
    assert( ctx->base.share->framebuffer_textures );
    for (i = 0; i < ARRAY_SIZE(ctx->base.share->framebuffer_textures); ++i)
        if (ctx->base.share->framebuffer_textures[i] == tex) return TRUE;

    return FALSE;
}

void set_context_attribute( TEB *teb, GLenum name, const void *value, size_t size )
{
    const struct context_attribute_desc *desc;
    struct context *ctx;

    if (!(ctx = get_current_context( teb, NULL, NULL ))) return;

    if ((desc = find_context_attribute( name )))
    {
        if (size && size != desc->size) ERR( "Invalid state attrib %#x parameter size %#zx\n", name, size );
        else
        {
            memcpy( (char *)ctx + desc->offset, value, desc->size );
            ctx->used |= desc->bit;
        }
    }
    else
    {
        if (ctx->used != -1) WARN( "Unsupported attribute on context %p/%p\n", teb->glCurrentRC, ctx );
        ctx->used |= -1;
    }
}

static BOOL copy_context_attributes( TEB *teb, const struct opengl_funcs *funcs, HGLRC dst_handle, struct context *dst,
                                     HGLRC src_handle, struct context *src, GLbitfield mask )
{
    HDC draw_hdc = teb->glReserved1[0], read_hdc = teb->glReserved1[1];
    struct context *old_ctx = get_current_context( teb, NULL, NULL );
    const struct opengl_funcs *old_funcs = teb->glTable;

    if (dst == old_ctx)
    {
        RtlSetLastWin32Error( ERROR_INVALID_HANDLE );
        return FALSE;
    }

    if (!mask) return TRUE;
    if (src->used == -1) FIXME( "Unsupported attributes on context %p/%p\n", src_handle, src );
    if (src != dst && dst->used == -1) FIXME( "Unsupported attributes on context %p/%p\n", dst_handle, dst );

    funcs->p_wglMakeCurrent( dst->hdc, &dst->base );

    dst->has_been_current = src->has_been_current;
    if (mask & GL_COLOR_BUFFER_BIT)
    {
        const GLfloat *floats = src->color_buffer.clear_color;
        funcs->p_glClearColor( floats[0], floats[1], floats[2], floats[3] );
    }
    dst->color_buffer = src->color_buffer;
    dst->pixel_mode = src->pixel_mode;
    if (mask & GL_DEPTH_BUFFER_BIT)
    {
        funcs->p_glDepthFunc( src->depth_buffer.depth_func );
        dst->depth_buffer = src->depth_buffer;
    }
    if (mask & GL_ENABLE_BIT)
    {
        if (src->enable.cull_face) funcs->p_glEnable( GL_CULL_FACE );
        else funcs->p_glDisable( GL_CULL_FACE );
        if (src->enable.depth_test) funcs->p_glEnable( GL_DEPTH_TEST );
        else funcs->p_glDisable( GL_DEPTH_TEST );
        if (src->enable.dither) funcs->p_glEnable( GL_DITHER );
        else funcs->p_glDisable( GL_DITHER );
        if (src->enable.fog) funcs->p_glEnable( GL_FOG );
        else funcs->p_glDisable( GL_FOG );
        if (src->enable.lighting) funcs->p_glEnable( GL_LIGHTING );
        else funcs->p_glDisable( GL_LIGHTING );
        if (src->enable.normalize) funcs->p_glEnable( GL_NORMALIZE );
        else funcs->p_glDisable( GL_NORMALIZE );
        dst->enable = src->enable;
    }
    if (mask & GL_HINT_BIT)
    {
        if (src->hint.perspective_correction) funcs->p_glHint( GL_PERSPECTIVE_CORRECTION_HINT, src->hint.perspective_correction );
        if (src->hint.point_smooth)           funcs->p_glHint( GL_POINT_SMOOTH_HINT, src->hint.perspective_correction );
        if (src->hint.line_smooth)            funcs->p_glHint( GL_LINE_SMOOTH_HINT, src->hint.perspective_correction );
        if (src->hint.polygon_smooth)         funcs->p_glHint( GL_POLYGON_SMOOTH_HINT, src->hint.perspective_correction );
        if (src->hint.fog)                    funcs->p_glHint( GL_FOG_HINT, src->hint.perspective_correction );
        if (src->hint.multisample_nv)         funcs->p_glHint( GL_MULTISAMPLE_FILTER_HINT_NV, src->hint.multisample_nv );
        dst->hint = src->hint;
    }
    if (mask & GL_LIGHTING_BIT)
    {
        funcs->p_glLightModelfv( GL_LIGHT_MODEL_AMBIENT, src->lighting.model.ambient );
        funcs->p_glLightModeli( GL_LIGHT_MODEL_TWO_SIDE, src->lighting.model.two_side );
        funcs->p_glShadeModel( src->lighting.shade_model );
        dst->lighting = src->lighting;
    }
    if (mask & GL_VIEWPORT_BIT)
    {
        funcs->p_glViewport( src->viewport.x, src->viewport.y, src->viewport.w, src->viewport.h );
        dst->viewport = src->viewport;
    }
    dst->used |= (src->used & mask);

    if (!old_ctx) funcs->p_wglMakeCurrent( NULL, NULL );
    else if (!old_funcs->p_wglMakeContextCurrentARB) old_funcs->p_wglMakeCurrent( draw_hdc, &old_ctx->base );
    else old_funcs->p_wglMakeContextCurrentARB( draw_hdc, read_hdc, &old_ctx->base );

    return dst->used != -1 && src->used != -1;
>>>>>>> 6ebd709 (proton_11.0-3 (GameNative fork))
}

static void unmap_vk_buffer( struct buffer *buffer )
{
    VkMemoryUnmapInfoKHR unmap_info =
    {
        .sType = VK_STRUCTURE_TYPE_MEMORY_UNMAP_INFO_KHR,
        .memory = buffer->vk_memory,
        .flags = VK_MEMORY_UNMAP_RESERVE_BIT_EXT,
    };
    VkResult vr;

    vr = buffer->vk_device->p_vkUnmapMemory2KHR( buffer->vk_device->vk_device, &unmap_info );
    if (vr) ERR( "VkMemoryUnmapInfoKHR failed: %x\n", vr);
}

static int compare_buffer_name( const void *key, const struct rb_entry *entry )
{
    struct buffer *buffer = RB_ENTRY_VALUE( entry, struct buffer, entry );
    return memcmp( key, &buffer->name, sizeof(buffer->name) );
}

static struct
{
    struct rb_tree map;
    struct vk_device *vk_device;
} buffers = { .map = { compare_buffer_name } };

static void free_buffer( const struct opengl_funcs *funcs, struct buffer *buffer )
{
    if (buffer->vk_memory)
    {
        if (buffer->map_ptr) unmap_vk_buffer( buffer );
        buffer->vk_device->p_vkFreeMemory( buffer->vk_device->vk_device, buffer->vk_memory, NULL );
    }
    if (buffer->gl_memory && funcs) funcs->p_glDeleteMemoryObjectsEXT( 1, &buffer->gl_memory );
    if (buffer->vm_ptr) NtFreeVirtualMemory( GetCurrentProcess(), &buffer->vm_ptr, &buffer->vm_size, MEM_RELEASE );
    free( buffer );
}

<<<<<<< HEAD
=======
static void release_buffers( const struct opengl_funcs *funcs, struct buffers *buffers )
{
    struct buffer *buffer, *next;

    if (--buffers->ref) return;

    RB_FOR_EACH_ENTRY_DESTRUCTOR( buffer, next, &buffers->map, struct buffer, entry )
        free_buffer( funcs, buffer );
    free( buffers );
}

static struct context *opengl_context_from_handle( TEB *teb, HGLRC handle, const struct opengl_funcs **funcs );

/* update handle context if it has been re-shared with another one */
static void update_handle_context( TEB *teb, HGLRC handle, struct wgl_handle *ptr )
{
    struct context *ctx = context_from_wgl_context( ptr->u.context ), *shared;
    const struct opengl_funcs *funcs = ptr->funcs, *share_funcs;

    if (ctx->tid) return; /* currently in use */
    if (ctx->share == (HGLRC)-1) return; /* not re-shared */

    shared = ctx->share ? opengl_context_from_handle( teb, ctx->share, &share_funcs ) : NULL;
    if (!funcs->p_wgl_context_reset( &ctx->base, ctx->hdc, shared ? &shared->base : NULL, ctx->attribs ))
    {
        WARN( "Failed to re-create context for wglShareLists\n" );
        return;
    }
    if (shared && shared->buffers)
    {
        release_buffers( funcs, ctx->buffers );
        ctx->buffers = shared->buffers;
        ctx->buffers->ref++;
    }
    ctx->share = (HGLRC)-1; /* initial shared context */
    copy_context_attributes( teb, funcs, handle, ctx, handle, ctx, ctx->used );
}

static struct context *opengl_context_from_handle( TEB *teb, HGLRC handle, const struct opengl_funcs **funcs )
{
    struct wgl_handle *entry;
    if (!(entry = get_handle_ptr( handle ))) return NULL;
    update_handle_context( teb, handle, entry );
    *funcs = entry->funcs;
    return context_from_wgl_context( entry->u.context );
}

static struct wgl_pbuffer *wgl_pbuffer_from_handle( HPBUFFERARB handle, const struct opengl_funcs **funcs )
{
    struct wgl_handle *entry;
    if (!(entry = get_handle_ptr( handle ))) return NULL;
    *funcs = entry->funcs;
    return entry->u.pbuffer;
}

static HANDLE alloc_handle( enum wgl_handle_type type, const struct opengl_funcs *funcs, void *user_ptr )
{
    HANDLE handle = 0;
    struct wgl_handle *ptr = NULL;

    if ((ptr = next_free))
        next_free = next_free->u.next;
    else if (handle_count < MAX_WGL_HANDLES)
        ptr = &wgl_handles[handle_count++];

    if (ptr)
    {
        ptr->funcs = funcs;
        ptr->u.context = user_ptr;
        handle = next_handle( ptr, type );
    }
    else RtlSetLastWin32Error( ERROR_NOT_ENOUGH_MEMORY );
    return handle;
}

static void free_handle_ptr( struct wgl_handle *ptr )
{
    ptr->handle |= 0xffff;
    ptr->u.next = next_free;
    ptr->funcs = NULL;
    next_free = ptr;
}

static void update_teb32_context( TEB *teb )
{
#ifdef _WIN64
    TEB32 *teb32;

    if (!teb->WowTebOffset) return;
    teb32 = (TEB32 *)((char *)teb + teb->WowTebOffset);

    teb32->glCurrentRC = (UINT_PTR)teb->glCurrentRC;
    teb32->glReserved1[0] = (UINT_PTR)teb->glReserved1[0];
    teb32->glReserved1[1] = (UINT_PTR)teb->glReserved1[1];
#endif
}

static int *memdup_attribs( const int *attribs )
{
    const int *attr;
    size_t size;
    int *copy;

    if (!(attr = attribs)) return NULL;
    while (*attr++) { /* nothing */ }

    size = (attr - attribs) * sizeof(*attr);
    if (!(copy = malloc( size ))) return NULL;
    memcpy( copy, attribs, size );
    return copy;
}

/* check if the extension is present in the list */
static BOOL has_extension( const char *list, const char *ext, size_t len )
{
    while (list)
    {
        while (*list == ' ') list++;
        if (!strncmp( list, ext, len ) && (!list[len] || list[len] == ' ')) return TRUE;
        list = strchr( list, ' ' );
    }
    return FALSE;
}

static const char *legacy_extensions[] =
{
    "WGL_EXT_extensions_string",
    "WGL_EXT_swap_control",
    NULL,
};

static const char *parse_gl_version( const char *gl_version, int *major, int *minor )
{
    const char *ptr = gl_version;

    *major = atoi( ptr );
    if (*major <= 0)
        ERR( "Invalid OpenGL major version %d.\n", *major );

    while (isdigit( *ptr )) ++ptr;
    if (*ptr++ != '.')
        ERR( "Invalid OpenGL version string %s.\n", debugstr_a(gl_version) );

    *minor = atoi( ptr );

    while (isdigit( *ptr )) ++ptr;
    return ptr;
}

static inline void ascii_to_unicode( WCHAR *dst, const char *src, size_t len )
{
    while (len--) *dst++ = (unsigned char)*src++;
}

static inline UINT asciiz_to_unicode( WCHAR *dst, const char *src )
{
    WCHAR *p = dst;
    while ((*p++ = *src++));
    return (p - dst) * sizeof(WCHAR);
}

static inline void unicode_to_ascii( char *dst, const WCHAR *src, size_t len )
{
    while (len--) *dst++ = *src++;
}

static HKEY reg_open_key( HKEY root, const WCHAR *name, ULONG name_len )
{
    UNICODE_STRING nameW = { name_len, name_len, (WCHAR *)name };
    OBJECT_ATTRIBUTES attr;
    HANDLE ret;

    attr.Length = sizeof(attr);
    attr.RootDirectory = root;
    attr.ObjectName = &nameW;
    attr.Attributes = 0;
    attr.SecurityDescriptor = NULL;
    attr.SecurityQualityOfService = NULL;

    return NtOpenKeyEx( &ret, MAXIMUM_ALLOWED, &attr, 0 ) ? 0 : ret;
}

static HKEY open_hkcu_key( const char *name )
{
    WCHAR bufferW[256];
    static HKEY hkcu;

    if (!hkcu)
    {
        char buffer[256];
        DWORD_PTR sid_data[(sizeof(TOKEN_USER) + SECURITY_MAX_SID_SIZE) / sizeof(DWORD_PTR)];
        DWORD i, len = sizeof(sid_data);
        SID *sid;

        if (NtQueryInformationToken( GetCurrentThreadEffectiveToken(), TokenUser, sid_data, len, &len ))
            return 0;

        sid = ((TOKEN_USER *)sid_data)->User.Sid;
        len = snprintf( buffer, sizeof(buffer), "\\Registry\\User\\S-%u-%u", sid->Revision,
                        MAKELONG( MAKEWORD( sid->IdentifierAuthority.Value[5],
                                            sid->IdentifierAuthority.Value[4] ),
                                  MAKEWORD( sid->IdentifierAuthority.Value[3],
                                            sid->IdentifierAuthority.Value[2] )));
        for (i = 0; i < sid->SubAuthorityCount; i++)
            len += snprintf( buffer + len, sizeof(buffer) - len, "-%u", sid->SubAuthority[i] );

        ascii_to_unicode( bufferW, buffer, len );
        hkcu = reg_open_key( NULL, bufferW, len * sizeof(WCHAR) );
    }

    return reg_open_key( hkcu, bufferW, asciiz_to_unicode( bufferW, name ) - sizeof(WCHAR) );
}

static ULONG query_reg_value( HKEY hkey, const WCHAR *name, KEY_VALUE_PARTIAL_INFORMATION *info, ULONG size )
{
    unsigned int name_size = name ? lstrlenW( name ) * sizeof(WCHAR) : 0;
    UNICODE_STRING nameW = { name_size, name_size, (WCHAR *)name };

    if (NtQueryValueKey( hkey, &nameW, KeyValuePartialInformation,
                         info, size, &size ))
        return 0;

    return size - FIELD_OFFSET(KEY_VALUE_PARTIAL_INFORMATION, Data);
}

static ULONG query_reg_ascii_value( HKEY hkey, const char *name, KEY_VALUE_PARTIAL_INFORMATION *info, ULONG size )
{
    WCHAR nameW[64];
    asciiz_to_unicode( nameW, name );
    return query_reg_value( hkey, nameW, info, size );
}

static DWORD get_ascii_config_key( HKEY defkey, HKEY appkey, const char *name,
                                   char *buffer, DWORD size )
{
    char buf[offsetof(KEY_VALUE_PARTIAL_INFORMATION, Data[4096])];
    KEY_VALUE_PARTIAL_INFORMATION *info = (void *)buf;

    if (appkey && query_reg_ascii_value( appkey, name, info, sizeof(buf) ))
    {
        size = min( info->DataLength, size - sizeof(WCHAR) ) / sizeof(WCHAR);
        unicode_to_ascii( buffer, (WCHAR *)info->Data, size );
        buffer[size] = 0;
        return 0;
    }

    if (defkey && query_reg_ascii_value( defkey, name, info, sizeof(buf) ))
    {
        size = min( info->DataLength, size - sizeof(WCHAR) ) / sizeof(WCHAR);
        unicode_to_ascii( buffer, (WCHAR *)info->Data, size );
        buffer[size] = 0;
        return 0;
    }

    return ERROR_FILE_NOT_FOUND;
}

static char *query_opengl_option( const char *name )
{
    WCHAR bufferW[MAX_PATH + 16], *p, *appname;
    HKEY defkey, appkey = 0;
    char buffer[4096];
    char *str = NULL;
    DWORD len;

    /* @@ Wine registry key: HKCU\Software\Wine\OpenGL */
    defkey = open_hkcu_key( "Software\\Wine\\OpenGL" );

    /* open the app-specific key */
    appname = NtCurrentTeb()->Peb->ProcessParameters->ImagePathName.Buffer;
    if ((p = wcsrchr( appname, '/' ))) appname = p + 1;
    if ((p = wcsrchr( appname, '\\' ))) appname = p + 1;
    len = lstrlenW( appname );

    if (len && len < MAX_PATH)
    {
        HKEY tmpkey;
        int i;

        for (i = 0; appname[i]; i++) bufferW[i] = RtlDowncaseUnicodeChar( appname[i] );
        bufferW[i] = 0;
        appname = bufferW;

        /* @@ Wine registry key: HKCU\Software\Wine\AppDefaults\app.exe\OpenGL */
        if ((tmpkey = open_hkcu_key( "Software\\Wine\\AppDefaults" )))
        {
            static const WCHAR openglW[] = {'\\','O','p','e','n','G','L',0};
            memcpy( appname + i, openglW, sizeof(openglW) );
            appkey = reg_open_key( tmpkey, appname, lstrlenW( appname ) * sizeof(WCHAR) );
            NtClose( tmpkey );
        }
    }

    if (!get_ascii_config_key( defkey, appkey, name, buffer, sizeof(buffer) ))
        str = strdup( buffer );

    if (appkey) NtClose( appkey );
    if (defkey) NtClose( defkey );
    return str;
}

static int string_array_cmp( const void *p1, const void *p2 )
{
    const char *const *s1 = p1;
    const char *const *s2 = p2;
    return strcmp( *s1, *s2 );
}

/* Check if a GL extension is supported */
static BOOL is_extension_supported( struct context *ctx, const char *extension )
{
    return bsearch( &extension, ctx->extension_array, ctx->extension_count,
                    sizeof(ctx->extension_array[0]), string_array_cmp ) != NULL;
}

static char *append_extension( char *ptr, const char *name )
{
    size_t size = strlen( name );
    memcpy( ptr, name, size );
    ptr += size;
    *ptr++ = ' ';
    return ptr;
}

/* build the extension string by filtering out the disabled extensions */
static GLubyte *filter_extensions( struct context *ctx, const char *extensions, const struct opengl_funcs *funcs )
{
    const char *end, **extra;
    size_t size;
    char *p, *str;

    size = strlen( extensions ) + 2;
    if (funcs->p_glImportMemoryWin32HandleEXT) size += strlen( "GL_EXT_memory_object_win32" ) + 1;
    if (funcs->p_glImportSemaphoreWin32HandleEXT) size += strlen( "GL_EXT_semaphore_win32" ) + 1;
    for (extra = legacy_extensions; *extra; extra++) size += strlen( *extra ) + 1;
    if (!(p = str = malloc( size ))) return NULL;

    TRACE( "GL_EXTENSIONS:\n" );

    for (;;)
    {
        while (*extensions == ' ') extensions++;
        if (!*extensions) break;

        if (!(end = strchr( extensions, ' ' ))) end = extensions + strlen( extensions );
        memcpy( p, extensions, end - extensions );
        p[end - extensions] = 0;

        if (is_extension_supported( ctx, p ))
        {
            TRACE( "++ %s\n", p );
            p += end - extensions;
            *p++ = ' ';
        }
        else
        {
            TRACE( "-- %s (disabled in context)\n", p );
        }
        extensions = end;
    }

    if (funcs->p_glImportMemoryWin32HandleEXT) p = append_extension( p, "GL_EXT_memory_object_win32" );
    if (funcs->p_glImportSemaphoreWin32HandleEXT) p = append_extension( p, "GL_EXT_semaphore_win32" );
    for (extra = legacy_extensions; *extra; extra++) p = append_extension( p, *extra );

    if (p != str) --p;
    *p = 0;
    return (GLubyte *)str;
}

/* Check if any GL extension from the list is supported */
static BOOL is_any_extension_supported( struct context *ctx, const char *extension )
{
    size_t len;

    /* We use the GetProcAddress function from the display driver to retrieve function pointers
     * for OpenGL and WGL extensions. In case of winex11.drv the OpenGL extension lookup is done
     * using glXGetProcAddress. This function is quite unreliable in the sense that its specs don't
     * require the function to return NULL when an extension isn't found. For this reason we check
     * if the OpenGL extension required for the function we are looking up is supported. */

    while ((len = strlen( extension )))
    {
        TRACE( "Checking for extension '%s'\n", extension );

        /* Check if the extension is part of the GL extension string to see if it is supported. */
        if (is_extension_supported( ctx, extension )) return TRUE;

        /* In general an OpenGL function starts as an ARB/EXT extension and at some stage
         * it becomes part of the core OpenGL library and can be reached without the ARB/EXT
         * suffix as well. In the extension table, these functions contain GL_VERSION_major_minor.
         * Check if we are searching for a core GL function */
        if (!strncmp( extension, "GL_VERSION_", 11 ))
        {
            int major = extension[11] - '0'; /* Move past 'GL_VERSION_' */
            int minor = extension[13] - '0';

            /* Compare the major/minor version numbers of the native OpenGL library and what is required by the function.
             * The gl_version string is guaranteed to have at least a major/minor and sometimes it has a release number as well. */
            if (ctx->major_version > major || (ctx->major_version == major && ctx->minor_version >= minor)) return TRUE;

            WARN( "The function requires OpenGL version '%d.%d' while your drivers only provide '%d.%d'\n",
                  major, minor, ctx->major_version, ctx->minor_version );
        }

        extension += len + 1;
    }

    return FALSE;
}

>>>>>>> 6ebd709 (proton_11.0-3 (GameNative fork))
static void set_gl_error( TEB *teb, GLenum error )
{
    const struct opengl_funcs *funcs = teb->glTable;
    struct opengl_client_context *client;

    if (!get_current_context( teb, NULL, NULL, &client )) return;
    if (!client->last_error && !(client->last_error = funcs->p_glGetError())) client->last_error = error;
}

static BOOL get_named_fbo_integer( struct opengl_context *ctx, struct opengl_drawable *draw, struct opengl_drawable *read,
                                   GLuint fbo, GLenum pname, GLint *data )
{
    if (fbo) return FALSE;

    if (pname == GL_READ_BUFFER)
    {
        *data = ctx->read_buffer;
        return TRUE;
    }
    if ((pname == GL_DRAW_BUFFER || pname == GL_DRAW_BUFFER0))
    {
        *data = ctx->draw_buffers[0];
        return TRUE;
    }
    if (pname >= GL_DRAW_BUFFER1 && pname <= GL_DRAW_BUFFER15)
    {
        *data = ctx->draw_buffers[pname - GL_DRAW_BUFFER0];
        return TRUE;
    }
    if (pname == GL_DOUBLEBUFFER)
    {
        *data = draw->doublebuffer;
        return TRUE;
    }
    if (pname == GL_STEREO)
    {
        *data = draw->stereo;
        return TRUE;
    }

    return FALSE;
}

static BOOL get_default_fbo_integer( struct opengl_context *ctx, struct opengl_drawable *draw, struct opengl_drawable *read,
                                     GLenum pname, GLint *data )
{
    if (pname == GL_READ_BUFFER) return get_named_fbo_integer( ctx, draw, read, ctx->read_fbo, pname, data );
    return get_named_fbo_integer( ctx, draw, read, ctx->draw_fbo, pname, data );
}

static BOOL get_target_fbo_integer( struct opengl_context *ctx, struct opengl_drawable *draw, struct opengl_drawable *read,
                                    GLenum target, GLenum pname, GLint *data )
{

    struct opengl_drawable *drawable = target == GL_READ_FRAMEBUFFER ? read : draw;
    GLuint fbo = target == GL_READ_FRAMEBUFFER ? ctx->read_fbo : ctx->draw_fbo;

    if (pname == GL_DOUBLEBUFFER && !fbo)
    {
        *data = drawable->doublebuffer;
        return TRUE;
    }
    if (pname == GL_STEREO && !fbo)
    {
        *data = drawable->stereo;
        return TRUE;
    }

    return FALSE;
}

static BOOL get_integer( TEB *teb, GLenum pname, GLint *data )
{
    const struct opengl_funcs *funcs = teb->glTable;
    struct opengl_drawable *draw, *read;
    struct opengl_context *ctx;

    if (!(ctx = get_current_context( teb, &draw, &read, NULL )))
    {
        set_gl_error( teb, GL_INVALID_OPERATION );
        return FALSE;
    }

    switch (pname)
    {
    case GL_DRAW_FRAMEBUFFER_BINDING:
        *data = ctx->draw_fbo;
        return TRUE;
    case GL_READ_FRAMEBUFFER_BINDING:
        *data = ctx->read_fbo;
        return TRUE;
    case GL_DEVICE_NODE_MASK_EXT:
        if (!funcs->p_query_renderer) break;
        return funcs->p_query_renderer( pname, data );
    }

    return get_default_fbo_integer( ctx, draw, read, pname, data );
}

<<<<<<< HEAD
void wrap_glGetUnsignedBytevEXT( TEB *teb, GLenum pname, GLubyte *data, PFN_glGetUnsignedBytevEXT p_glGetUnsignedBytevEXT )
=======
void wrap_glGetUnsignedBytevEXT( TEB *teb, GLenum pname, GLubyte *data )
{
    const struct opengl_funcs *funcs = teb->glTable;

    switch (pname)
    {
    case GL_DEVICE_LUID_EXT:
        if (!funcs->p_query_renderer) break;
        funcs->p_query_renderer( pname, data );
        return;
    }

    return funcs->p_glGetUnsignedBytevEXT( pname, data );
}

static const GLubyte *override_vendor( GLenum name, const GLubyte *orig )
{
    static int override_vendor = -1;

    if (override_vendor == -1)
    {
        int fd;
        char buffer[4096], *env;
        int sz;

        override_vendor = 0;
        if ((env = getenv("WINE_GL_VENDOR_REPORT_AMD")))
        {
            override_vendor = env[0] != '0';
        }
        else
        {
            fd = open("/proc/self/cmdline", O_RDONLY);
            if (fd != -1)
            {
                if ((sz = read(fd, buffer, sizeof(buffer) - 1)) > 0)
                {
                    buffer[sz] = 0;
                    if (strstr(buffer, "\\Paradox Launcher.exe") || strstr(buffer, "Red Tie Runner.exe"))
                    {
                        FIXME("HACK: overriding GL vendor and renderer.\n");
                        override_vendor = 1;
                    }
                }
                close(fd);
            }
        }
    }

    if (!override_vendor) return orig;

    if (name == GL_RENDERER)
    {
        if (orig && (strstr((const char *)orig, "NVIDIA") || strstr((const char *)orig, "Intel"))) return (const GLubyte *)"AMD Radeon Graphics";
        return orig;
    }
    if (name == GL_VENDOR)
    {
        if (orig && (strstr((const char *)orig, "NVIDIA") || strstr((const char *)orig, "Intel"))) return (const GLubyte *)"AMD";
        return orig;
    }
    return orig;
}

const GLubyte *wrap_glGetString( TEB *teb, GLenum name )
{
    const struct opengl_funcs *funcs = teb->glTable;
    const GLubyte *ret;

    if ((ret = funcs->p_glGetString( name )))
    {
        if (name == GL_VENDOR && funcs->p_wglQueryCurrentRendererStringWINE)
        {
            const char *vendor = funcs->p_wglQueryCurrentRendererStringWINE( WGL_RENDERER_VENDOR_ID_WINE );
            return override_vendor( name, vendor ? (const GLubyte *)vendor : ret );
        }
        if (name == GL_VENDOR) return override_vendor( name, ret );
        if (name == GL_RENDERER && funcs->p_wglQueryCurrentRendererStringWINE)
        {
            const char *renderer = funcs->p_wglQueryCurrentRendererStringWINE( WGL_RENDERER_DEVICE_ID_WINE );
            return override_vendor( name, renderer ? (const GLubyte *)renderer : ret );
        }
        if (name == GL_RENDERER) return override_vendor( name, ret );
        if (name == GL_EXTENSIONS)
        {
            struct context *ctx = get_current_context( teb, NULL, NULL );
            GLubyte **extensions = &ctx->extensions;
            if (*extensions || (*extensions = filter_extensions( ctx, (const char *)ret, funcs ))) return *extensions;
        }
        else if (name == GL_VERSION)
        {
            struct context *ctx = get_current_context( teb, NULL, NULL );
            if (ctx->wow64_version) return (const GLubyte *)ctx->wow64_version;
        }
    }

    return ret;
}

const GLubyte *wrap_glGetStringi( TEB *teb, GLenum name, GLuint index )
>>>>>>> 6ebd709 (proton_11.0-3 (GameNative fork))
{
    const struct opengl_funcs *funcs = teb->glTable;

    switch (pname)
    {
    case GL_DEVICE_LUID_EXT:
        if (!funcs->p_query_renderer) break;
        funcs->p_query_renderer( pname, data );
        return;
    }

    return p_glGetUnsignedBytevEXT( pname, data );
}

static BOOL initialize_vk_device( TEB *teb, const struct opengl_context *ctx )
{
<<<<<<< HEAD
    const struct opengl_funcs *funcs = teb->glTable;
=======
    const struct registry_entry *entry_a = a, *entry_b = b;
    return strcmp( entry_a->name, entry_b->name );
}

static BOOL ignore_extenstions_for_get_proc_address(void)
{
    static int cached = -1;

    if (cached == -1)
    {
        const char *sgi;

        cached = (sgi = getenv( "SteamGameId" )) && (
                 !strcmp( sgi, "2293310" )
                 || !strcmp( sgi, "2914160" )
                 );
    }

    return cached;
}

PROC wrap_wglGetProcAddress( TEB *teb, LPCSTR name )
{
    const struct registry_entry entry = {.name = name}, *found;
    struct opengl_funcs *funcs = teb->glTable;
    const void **func_ptr;
    struct context *ctx;

    /* Without an active context opengl32 doesn't know to what
     * driver it has to dispatch wglGetProcAddress.
     */
    if (!(ctx = get_current_context( teb, NULL, NULL )))
    {
        WARN( "No active WGL context found\n" );
        return (void *)-1;
    }

    if (!(found = bsearch( &entry, extension_registry, extension_registry_size, sizeof(entry), registry_entry_cmp )))
    {
        WARN( "Function %s unknown\n", name );
        return (void *)-1;
    }

    func_ptr = (const void **)((char *)funcs + found->offset);
    if (!*func_ptr)
    {
        void *driver_func = funcs->p_wglGetProcAddress( name );

        if (!ignore_extenstions_for_get_proc_address() && !is_any_extension_supported( ctx, found->extension ))
        {
            unsigned int i;
            static const struct { const char *name, *alt; } alternatives[] =
            {
                { "glCopyTexSubImage3DEXT", "glCopyTexSubImage3D" },     /* needed by RuneScape */
                { "glVertexAttribDivisor", "glVertexAttribDivisorARB"},  /* needed by Caffeine */
                { "glCompressedTexImage2DARB", "glCompressedTexImage2D" }, /* needed by Grim Fandango Remastered */
            };

            for (i = 0; i < ARRAY_SIZE(alternatives); i++)
            {
                if (strcmp( name, alternatives[i].name )) continue;
                WARN( "Extension %s required for %s not supported, trying %s\n", found->extension,
                      name, alternatives[i].alt );
                return wrap_wglGetProcAddress( teb, alternatives[i].alt );
            }

            WARN( "Extension %s required for %s not supported\n", found->extension, name );
            return (void *)-1;
        }

        if (driver_func == NULL)
        {
            WARN( "Function %s not supported by driver\n", name );
            return (void *)-1;
        }

        *func_ptr = driver_func;
    }

    /* Return the index into the extension registry instead of a useless
     * function pointer, PE side will returns its own function pointers.
     */
    return (void *)(UINT_PTR)(found - extension_registry);
}

BOOL wrap_wglCopyContext( TEB *teb, HGLRC hglrcSrc, HGLRC hglrcDst, UINT mask )
{
    const struct opengl_funcs *src_funcs, *dst_funcs;
    struct context *src, *dst;
    BOOL ret = FALSE;

    if (!(src = opengl_context_from_handle( teb, hglrcSrc, &src_funcs ))) return FALSE;
    if (!(dst = opengl_context_from_handle( teb, hglrcDst, &dst_funcs ))) return FALSE;
    else ret = copy_context_attributes( teb, dst_funcs, hglrcDst, dst, hglrcSrc, src, mask );

    return ret;
}

static BOOL initialize_vk_device( TEB *teb, struct context *ctx )
{
    struct opengl_funcs *funcs = teb->glTable;
>>>>>>> 6ebd709 (proton_11.0-3 (GameNative fork))
    VkPhysicalDevice *vk_physical_devices = NULL;
    struct vk_device *vk_device = NULL;
    GLint uuid_count = 0, i, j;
    VkResult vr;

    static PFN_vkCreateDevice p_vkCreateDevice;
    static PFN_vkEnumeratePhysicalDevices p_vkEnumeratePhysicalDevices;
    static PFN_vkGetPhysicalDeviceFeatures2KHR p_vkGetPhysicalDeviceFeatures2KHR;
    static PFN_vkGetPhysicalDeviceMemoryProperties p_vkGetPhysicalDeviceMemoryProperties;
    static PFN_vkGetPhysicalDeviceProperties2KHR p_vkGetPhysicalDeviceProperties2KHR;

    if (buffers.vk_device) return TRUE; /* already initialized */
    if (!ctx->extensions[GL_EXT_memory_object_fd] )
    {
        TRACE( "GL_EXT_memory_object_fd is not supported\n" );
        return FALSE;
    }

    if (!vk_funcs)
    {
        PFN_vkCreateInstance p_vkCreateInstance;
        static const char *instance_extensions[] =
        {
            "VK_KHR_get_physical_device_properties2",
        };
        VkApplicationInfo app_info =
        {
            .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
            .pEngineName = "Wine WGL",
            .engineVersion = 1,
        };
        VkInstanceCreateInfo create_info =
        {
            .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
            .pApplicationInfo = &app_info,
            .ppEnabledExtensionNames = instance_extensions,
            .enabledExtensionCount = ARRAYSIZE(instance_extensions),
        };

        if (!(vk_funcs = __wine_get_vulkan_driver( WINE_VULKAN_DRIVER_VERSION ))) return FALSE;
        if (!vk_funcs->p_vkGetInstanceProcAddr
            || !(p_vkCreateInstance = (void *)vk_funcs->p_vkGetInstanceProcAddr( NULL, "vkCreateInstance" )))
            return FALSE;
        if ((vr = p_vkCreateInstance( &create_info, NULL, &vk_instance )))
        {
            WARN( "Failed to create a Vulkan instance, vr %d.\n", vr );
            return FALSE;
        }
#define GET_VK_FUNC(name) p_##name = (void *)vk_funcs->p_vkGetInstanceProcAddr( vk_instance, #name )
        GET_VK_FUNC( vkCreateDevice );
        GET_VK_FUNC( vkDestroyInstance );
        GET_VK_FUNC( vkEnumeratePhysicalDevices );
        GET_VK_FUNC( vkGetPhysicalDeviceFeatures2KHR );
        GET_VK_FUNC( vkGetPhysicalDeviceMemoryProperties );
        GET_VK_FUNC( vkGetPhysicalDeviceProperties2KHR );
#undef GET_VK_FUNC
    }
    if (!vk_instance) return FALSE;

    funcs->p_glGetIntegerv( GL_NUM_DEVICE_UUIDS_EXT, &uuid_count );
    for (i = 0; i < uuid_count; i++)
    {
        GLubyte uuid[GL_UUID_SIZE_EXT];
        struct rb_entry *entry;
        uint32_t count = 0;

        funcs->p_glGetUnsignedBytei_vEXT( GL_DEVICE_UUID_EXT, i, uuid );
        if ((entry = rb_get( &vk_devices, uuid )))
        {
            vk_device = RB_ENTRY_VALUE( entry, struct vk_device, entry );
            if (!vk_device->vk_device) continue; /* known incompatible device */
            TRACE( "Found existing device %p for uuid %s\n", vk_device, debugstr_guid(&vk_device->uuid) );
            buffers.vk_device = vk_device;
            free( vk_physical_devices );
            return TRUE;
        }

        if (!(vk_device = calloc( 1, sizeof(*vk_device) ))) return FALSE;
        memcpy( &vk_device->uuid, uuid, sizeof(uuid) );
        rb_put( &vk_devices, uuid, &vk_device->entry );

        if (!vk_physical_devices)
        {
            vr = p_vkEnumeratePhysicalDevices( vk_instance, &count, NULL );
            if (!vr && count)
            {
                vk_physical_devices = calloc( count, sizeof(*vk_physical_devices) );
                vr = p_vkEnumeratePhysicalDevices( vk_instance, &count, vk_physical_devices );
            }
            if (vr || !count)
            {
                WARN( "Could not get vulkan physical devices: %d\n", vr );
                continue;
            }
        }

        for (j = 0; j < count; j++)
        {
            static const char *device_extensions[] =
            {
                "VK_KHR_external_memory",
                "VK_KHR_external_memory_fd",
                "VK_EXT_map_memory_placed",
                "VK_KHR_map_memory2",
            };
            VkPhysicalDeviceIDProperties id_props =
            {
                .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES,
            };
            VkPhysicalDeviceProperties2 props =
            {
                .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2,
                .pNext = &id_props,
            };
            float priority = 0.0f;
            VkDeviceQueueCreateInfo queue_info =
            {
                .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
                .queueCount = 1,
                .pQueuePriorities = &priority,
            };
            VkDeviceCreateInfo device_info =
            {
                .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
                .queueCreateInfoCount = 1,
                .pQueueCreateInfos = &queue_info,
                .enabledExtensionCount = ARRAYSIZE(device_extensions),
                .ppEnabledExtensionNames = device_extensions,
            };
            VkPhysicalDeviceMapMemoryPlacedFeaturesEXT map_placed_feature =
            {
                .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAP_MEMORY_PLACED_FEATURES_EXT,
            };
            VkPhysicalDeviceFeatures2 features =
            {
                .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
                .pNext = &map_placed_feature,
            };

            p_vkGetPhysicalDeviceProperties2KHR( vk_physical_devices[j], &props );
            if (memcmp( id_props.deviceUUID, uuid, sizeof(uuid) )) continue;

            p_vkGetPhysicalDeviceFeatures2KHR( vk_physical_devices[j], &features );
            if (!map_placed_feature.memoryMapPlaced || !map_placed_feature.memoryUnmapReserve)
            {
                WARN( "Device %s does not support placed memory mapping\n", debugstr_guid(&vk_device->uuid) );
                continue;
            }

            p_vkGetPhysicalDeviceMemoryProperties( vk_physical_devices[j], &vk_device->memory_properties );
            vr = p_vkCreateDevice( vk_physical_devices[j], &device_info, NULL, &vk_device->vk_device );
            if (vr)
            {
                WARN( "Could not create vulkan device: %d\n", vr );
                continue;
            }

#define GET_VK_FUNC(name) vk_device->p_##name = (void *)vk_funcs->p_vkGetDeviceProcAddr( vk_device->vk_device, #name )
            GET_VK_FUNC( vkAllocateMemory );
            GET_VK_FUNC( vkDestroyDevice );
            GET_VK_FUNC( vkFreeMemory );
            GET_VK_FUNC( vkGetMemoryFdKHR );
            GET_VK_FUNC( vkMapMemory2KHR );
            GET_VK_FUNC( vkUnmapMemory2KHR );
            GET_VK_FUNC( vkFlushMappedMemoryRanges );
#undef GET_VK_FUNC
            TRACE( "Created %p device for uuid %s\n", vk_device, debugstr_guid(&vk_device->uuid) );
            free( vk_physical_devices );
            return TRUE;
        }
    }

    free( vk_physical_devices );
    WARN( "Could not find compatible Vulkan device\n" );
    return FALSE;
}

<<<<<<< HEAD
static void init_client_context( TEB *teb, struct opengl_client_context *client, const struct opengl_context *ctx )
{
#define USE_GL_EXT(x) #x,
    static const char *extension_names[] = { ALL_EGL_EXTS ALL_GL_EXTS ALL_WGL_EXTS };
#undef USE_GL_EXT
    const char *vendor, *device;
    const struct opengl_funcs *funcs = teb->glTable;
    struct opengl_drawable *draw = ctx->draw;
    size_t count = 0, i;
=======
static BOOL fs_hack_is_integer(void)
{
    static int is_int = -1;
    if (is_int < 0)
    {
        const char *e = getenv( "WINE_FULLSCREEN_INTEGER_SCALING" );
        is_int = e && strcmp( e, "0" );
    }
    TRACE( "is_interger_scaling: %s\n", is_int ? "TRUE" : "FALSE" );
    return is_int;
}

static const char *fs_hack_gamma_vertex_shader_src =
"#version 330\n"
"\n"
"const vec4 square[4] = vec4[4](\n"
"    vec4(-1.0, -1.0, 0.0, 1.0),\n"
"    vec4(-1.0, 1.0, 0.0, 1.0),\n"
"    vec4(1.0, -1.0, 0.0, 1.0),\n"
"    vec4(1.0, 1.0, 0.0, 1.0)\n"
");\n"
"const vec2 texsq[4] = vec2[4](\n"
"    vec2(0.0, 0.0),\n"
"    vec2(0.0, 1.0),\n"
"    vec2(1.0, 0.0),\n"
"    vec2(1.0, 1.0)\n"
");\n"
"\n"
"out vec2 texCoord;\n"
"\n"
"void main(void)\n"
"{\n"
"    gl_Position = square[gl_VertexID];\n"
"    texCoord = texsq[gl_VertexID];\n"
"}\n"
;

static const char *fs_hack_gamma_frag_shader_src =
"#version 330\n"
"\n"
"uniform sampler2D tex;\n"
"in vec2 texCoord;\n"
"layout (std140) uniform ramp {\n"
"    vec3 values[256];\n"
"};\n"
"\n"
"layout(location = 0) out vec4 outColor;\n"
"\n"
"vec3 color_from_index(vec3 index)\n"
"{\n"
"    ivec3 i = ivec3(index);\n"
"    return vec3(values[i.r].r, values[i.g].g, values[i.b].b);\n"
"}\n"
"\n"
"void main(void)\n"
"{\n"
"    vec3 lookup = texture(tex, texCoord).xyz * 255.0;\n"
"    vec3 lookup1, lookup2;\n"
"    lookup1 = floor(lookup);\n"
"    lookup2 = ceil(lookup);\n"
"    outColor.xyz = mix(color_from_index(lookup1), color_from_index(lookup2), lookup - lookup1);\n"
"    outColor.a = 1.0;\n"
"}\n"
;

#define GAMMA_RAMP_SIZE 256

static const float *fs_hack_get_default_gamma_ramp(void)
{
    static float default_gamma_ramp[GAMMA_RAMP_SIZE * 4];
    static BOOL initialized;
    unsigned int i;

    if (!initialized)
    {
        for (i = 0; i < GAMMA_RAMP_SIZE; i++)
        {
            default_gamma_ramp[i * 4] = i / (float)(GAMMA_RAMP_SIZE - 1);
            default_gamma_ramp[i * 4 + 1] = i / (float)(GAMMA_RAMP_SIZE - 1);
            default_gamma_ramp[i * 4 + 2] = i / (float)(GAMMA_RAMP_SIZE - 1);
        }
        initialized = TRUE;
    }
    return default_gamma_ramp;
}

static void fs_hack_setup_gamma_shader( struct wgl_context *ctx, const struct opengl_funcs *funcs )
{
    GLint success;
    GLuint vshader, fshader, program, prev_program, ramp_index, tex_loc;
    char errstr[512];
    const float *default_gamma_ramp = fs_hack_get_default_gamma_ramp();

    funcs->p_glGetIntegerv( GL_CURRENT_PROGRAM, (GLint *)&prev_program );

    vshader = funcs->p_glCreateShader( GL_VERTEX_SHADER );
    if (vshader == 0)
    {
        ERR( "Failed to create gamma vertex shader\n" );
        return;
    }
    funcs->p_glShaderSource( vshader, 1, &fs_hack_gamma_vertex_shader_src, NULL );
    funcs->p_glCompileShader( vshader );

    funcs->p_glGetShaderiv( vshader, GL_COMPILE_STATUS, &success );
    if (!success)
    {
        funcs->p_glGetShaderInfoLog( vshader, sizeof(errstr), NULL, errstr );
        ERR( "Compiling gamma vertex shader failed: %s\n", errstr );
        funcs->p_glDeleteShader( vshader );
        return;
    }

    /* fragment shader */
    fshader = funcs->p_glCreateShader( GL_FRAGMENT_SHADER );
    if (fshader == 0)
    {
        ERR( "Failed to create gamma fragment shader\n" );
        funcs->p_glDeleteShader( vshader );
        return;
    }
    funcs->p_glShaderSource( fshader, 1, &fs_hack_gamma_frag_shader_src, NULL );
    funcs->p_glCompileShader( fshader );

    funcs->p_glGetShaderiv( fshader, GL_COMPILE_STATUS, &success );
    if (!success)
    {
        funcs->p_glGetShaderInfoLog( fshader, sizeof(errstr), NULL, errstr );
        ERR( "Compiling gamma fragment shader failed: %s\n", errstr );
        funcs->p_glDeleteShader( fshader );
        funcs->p_glDeleteShader( vshader );
        return;
    }

    /* gamma program */
    program = funcs->p_glCreateProgram();
    if (program == 0)
    {
        ERR( "Failed to create gamma program\n" );
        funcs->p_glDeleteShader( fshader );
        funcs->p_glDeleteShader( vshader );
        return;
    }

    funcs->p_glAttachShader( program, vshader );
    funcs->p_glAttachShader( program, fshader );

    funcs->p_glLinkProgram( program );

    funcs->p_glGetProgramiv( program, GL_LINK_STATUS, &success );
    if (!success)
    {
        funcs->p_glGetProgramInfoLog( program, sizeof(errstr), NULL, errstr );
        ERR( "Linking gamma shader failed: %s\n", errstr );
        funcs->p_glDeleteProgram( program );
        funcs->p_glDeleteShader( fshader );
        funcs->p_glDeleteShader( vshader );
        return;
    }

    funcs->p_glDeleteShader( fshader );
    funcs->p_glDeleteShader( vshader );

    if (ctx->is_core)
        funcs->p_glGenBuffers( 1, &ctx->gamma_ramp );
    else
        ctx->gamma_ramp = 0x10001;
    funcs->p_glBindBuffer( GL_UNIFORM_BUFFER, ctx->gamma_ramp );
    funcs->p_glBufferData( GL_UNIFORM_BUFFER, sizeof(float) * 4 * GAMMA_RAMP_SIZE, default_gamma_ramp, GL_DYNAMIC_DRAW );

    ramp_index = funcs->p_glGetUniformBlockIndex( program, "ramp" );
    funcs->p_glUniformBlockBinding( program, ramp_index, 0 );

    funcs->p_glUseProgram( program );

    tex_loc = funcs->p_glGetUniformLocation( program, "tex" );
    funcs->p_glUniform1i( tex_loc, 0 );

    ctx->gamma_program = program;
    funcs->p_glUseProgram( prev_program );
}

static void make_context_current( TEB *teb, const struct opengl_funcs *funcs, HDC draw_hdc, HDC read_hdc,
                                  HGLRC hglrc, struct context *ctx )
{
    DWORD tid = HandleToULong(teb->ClientId.UniqueThread);
    size_t size = ARRAYSIZE(legacy_extensions) - 1, count = 0;
    const char *version, *rest = "", **extensions;
    int i, j, profile;
>>>>>>> 6ebd709 (proton_11.0-3 (GameNative fork))

    if (!funcs->p_wglQueryCurrentRendererStringWINE) vendor = NULL;
    else vendor = funcs->p_wglQueryCurrentRendererStringWINE( WGL_RENDERER_VENDOR_ID_WINE );
    if (!vendor) vendor = (const char *)funcs->p_glGetString( GL_VENDOR );
    lstrcpynA( client->vendor_name, vendor, ARRAY_SIZE(client->vendor_name) );

    if (!funcs->p_wglQueryCurrentRendererStringWINE) device = NULL;
    else device = funcs->p_wglQueryCurrentRendererStringWINE( WGL_RENDERER_DEVICE_ID_WINE );
    if (!device) device = (const char *)funcs->p_glGetString( GL_RENDERER );
    lstrcpynA( client->device_name, device, ARRAY_SIZE(client->device_name) );

    if (is_win64 && is_wow64() && !ctx->extensions[GL_MESA_map_buffer_client_pointer] &&
        !initialize_vk_device( teb, ctx ) && !ctx->extensions[GL_AMD_pinned_memory])
    {
        if (client->attrs.major > 4 || (client->attrs.major == 4 && client->attrs.minor > 3))
        {
            const char *rest = strchr( client->version_str, ' ');
            FIXME( "GL version %d.%d is not supported on wow64, using 4.3\n", client->attrs.major, client->attrs.minor );
            client->attrs.major = 4;
            client->attrs.minor = 3;
            snprintf( client->version_str, ARRAY_SIZE(client->version_str), "4.3%s", rest ? rest : "" );
        }
        if (client->extensions[GL_ARB_buffer_storage])
        {
            FIXME( "Disabling has_GL_ARB_buffer_storage extension on wow64\n" );
            client->extensions[GL_ARB_buffer_storage] = FALSE;
        }
    }

    TRACE( "context %p attributes %s version %s\n", client, debugstr_opengl_context_attrs( &client->attrs ), client->version_str );

    for (i = MIN_GL_EXTENSION; i <= MAX_GL_EXTENSION; i++) if (client->extensions[i]) client->extension_array[count++] = i;
    if (client->extensions[WGL_EXT_extensions_string]) client->extension_array[count++] = WGL_EXT_extensions_string;
    if (client->extensions[WGL_EXT_swap_control])      client->extension_array[count++] = WGL_EXT_swap_control;
    client->extension_count = count;

    if (TRACE_ON(opengl)) for (i = 0; i < count; i++) TRACE( "++ %s\n", extension_names[client->extension_array[i]] );

    funcs->p_glViewport( 0, 0, draw->virtual_size.cx, draw->virtual_size.cy );
    funcs->p_glScissor( 0, 0, draw->virtual_size.cx, draw->virtual_size.cy );

    client->initialized = TRUE;
}

static void free_client_pointer_ranges( TEB *teb, GLbitfield flags )
{
    const struct opengl_funcs *funcs = teb->glTable;
    GLsizeiptr size;
    void *ptr;

    while ((ptr = funcs->p_glReleaseClientPointerRangeMESA( flags, &size )))
    {
        SIZE_T alloc_size = size;
        NtFreeVirtualMemory( GetCurrentProcess(), &ptr, &alloc_size, MEM_RELEASE );
    }
}

BOOL wrap_wglDeleteContext( TEB *teb, HGLRC client_context )
{
    const struct opengl_funcs *funcs = get_context_funcs( client_context );
    struct opengl_context *ctx = opengl_context_from_handle( client_context );

    UINT64 root_context = opengl_client_context_from_client( client_context )->root_context;
    bool use_client_pointer = is_wow64() && ctx->extensions[GL_MESA_map_buffer_client_pointer];

    funcs->p_context_destroy( ctx );

    /* destroy the context first to release client memory for still mapped buffers */
    if (use_client_pointer)
    {
        struct set_root_context_params params = { .teb = NtCurrentTeb() };

        params.root_context = root_context;
        set_root_context( &params );

        free_client_pointer_ranges( teb, GL_CLIENT_POINTER_RELEASE_ALL_MESA );

        params.root_context = 0;
        set_root_context( &params );
    }

    return TRUE;
}

static void pop_default_fbo_buffers( TEB *teb )
{
    const struct opengl_funcs *funcs = teb->glTable;
    struct opengl_drawable *draw;
    struct opengl_context *ctx;

<<<<<<< HEAD
=======
    ctx->tid = tid;
    teb->glReserved1[0] = draw_hdc;
    teb->glReserved1[1] = read_hdc;
    teb->glCurrentRC = hglrc;
    teb->glTable = (void *)funcs;
    if (!ctx->has_been_current)
    {
        struct opengl_drawable *draw, *read;
        if (get_current_context( teb, &draw, &read ))
        {
            ctx->has_been_current = TRUE;
            ctx->color_buffer.draw_buffers[0] = draw->doublebuffer ? GL_BACK : GL_FRONT;
            ctx->pixel_mode.read_buffer = read->doublebuffer ? GL_BACK : GL_FRONT;
        }
    }
>>>>>>> 6ebd709 (proton_11.0-3 (GameNative fork))
    pop_default_fbo( teb );
    pop_default_fbo_buffers( teb );

<<<<<<< HEAD
    if (!(ctx = get_current_context( teb, &draw, NULL, NULL ))) return;
    if (!ctx->draw_fbo)
=======
    if (ctx->major_version) return; /* already synced */

    version = (const char *)funcs->p_glGetString( GL_VERSION );
    if (version) rest = parse_gl_version( version, &ctx->major_version, &ctx->minor_version );
    if (!ctx->major_version) ctx->major_version = 1;
    TRACE( "context %p version %d.%d\n", ctx, ctx->major_version, ctx->minor_version );

    if (funcs->p_glImportMemoryWin32HandleEXT) size++;
    if (funcs->p_glImportSemaphoreWin32HandleEXT) size++;

    if (ctx->major_version >= 3)
>>>>>>> 6ebd709 (proton_11.0-3 (GameNative fork))
    {
        if (!ctx->draw_buffer_count) wrap_glDrawBuffer( teb, ctx->draw_buffers[0], funcs->p_glDrawBuffer );
        else wrap_glDrawBuffers( teb, ctx->draw_buffer_count, ctx->draw_buffers, funcs->p_glDrawBuffers );
    }
<<<<<<< HEAD
    if (!ctx->read_fbo) wrap_glReadBuffer( teb, ctx->read_buffer, funcs->p_glReadBuffer );
=======
    else
    {
        const char *str = (const char *)funcs->p_glGetString( GL_EXTENSIONS );
        size_t len = strlen( str );
        const char *p;
        char *ext;
        if (!str) str = "";
        if ((len = strlen( str )) && str[len - 1] == ' ') len--;
        if (*str) size++;
        for (p = str; p < str + len; p++) if (*p == ' ') size++;
        if (!(extensions = malloc( size * sizeof(*extensions) + len + 1 ))) return;
        ext = (char *)&extensions[size];
        memcpy( ext, str, len );
        ext[len] = 0;
        if (*ext) extensions[count++] = ext;
        while (*ext)
        {
            if (*ext == ' ')
            {
                *ext = 0;
                extensions[count++] = ext + 1;
            }
            ext++;
        }
    }

    if (!disabled && !(disabled = query_opengl_option( "DisabledExtensions" ))) disabled = "";
    if (!enabled && !(enabled = query_opengl_option( "EnabledExtensions" ))) enabled = "";
    if (*enabled || *disabled)
    {
        for (i = 0, j = 0; i < count; i++)
        {
            size_t len = strlen( extensions[i] );
            if (!has_extension( disabled, extensions[i], len ) && (!*enabled || has_extension( enabled, extensions[i], len )))
                extensions[j++] = extensions[i];
            else
                TRACE( "-- %s (disabled by config)\n", extensions[i] );
        }
        count = j;
    }

    if (funcs->p_glImportMemoryWin32HandleEXT) extensions[count++] = "GL_EXT_memory_object_win32";
    if (funcs->p_glImportSemaphoreWin32HandleEXT) extensions[count++] = "GL_EXT_semaphore_win32";
    for (i = 0; legacy_extensions[i]; i++) extensions[count++] = legacy_extensions[i];
    qsort( extensions, count, sizeof(*extensions), string_array_cmp );
    ctx->extension_array = extensions;
    ctx->extension_count = count;

    if (is_win64 && ctx->buffers && !initialize_vk_device( teb, ctx )
        && !(ctx->use_pinned_memory = is_extension_supported( ctx, "GL_AMD_pinned_memory" )))
    {
        if (ctx->major_version > 4 || (ctx->major_version == 4 && ctx->minor_version > 3))
        {
            FIXME( "GL version %d.%d is not supported on wow64, using 4.3\n", ctx->major_version, ctx->minor_version );
            ctx->major_version = 4;
            ctx->minor_version = 3;
            asprintf( &ctx->wow64_version, "4.3%s", rest );
        }
        for (i = 0, j = 0; i < count; i++)
        {
            const char *ext = extensions[i];
            if (!strcmp( ext, "GL_ARB_buffer_storage" ) || !strcmp( ext, "GL_ARB_buffer_storage" ))
            {
                FIXME( "Disabling %s extension on wow64\n", ext );
                continue;
            }
            extensions[j++] = ext;
        }
        ctx->extension_count = j;
    }

    if (TRACE_ON(opengl)) for (i = 0; i < count; i++) TRACE( "++ %s\n", extensions[i] );

    funcs->p_glGetIntegerv( GL_CONTEXT_PROFILE_MASK, &profile );
    ctx->base.is_core = !!(profile & GL_CONTEXT_CORE_PROFILE_BIT);
    ctx->base.has_GL_ARB_viewport_array = is_extension_supported( ctx, "GL_ARB_viewport_array" );
    ctx->base.has_GL_ARB_clip_control = is_extension_supported( ctx, "GL_ARB_clip_control" );
    ctx->base.has_GL_ATI_fragment_shader = !ctx->base.is_core && is_extension_supported( ctx, "GL_ATI_fragment_shader" );
    ctx->base.has_GL_ARB_fragment_program = !ctx->base.is_core && is_extension_supported( ctx, "GL_ARB_fragment_program" );
    ctx->base.has_GL_ARB_vertex_program = !ctx->base.is_core && is_extension_supported( ctx, "GL_ARB_vertex_program" );
    ctx->base.integer_scaling = fs_hack_is_integer();
    if (!ctx->base.gamma_program) fs_hack_setup_gamma_shader( &ctx->base, funcs );
    /* Drawable's FBO could've changed in driver. */
    pop_default_fbo( teb );
}

BOOL wrap_wglMakeCurrent( TEB *teb, HDC hdc, HGLRC hglrc )
{
    DWORD tid = HandleToULong(teb->ClientId.UniqueThread);
    struct context *ctx, *prev = get_current_context( teb, NULL, NULL );
    const struct opengl_funcs *funcs = teb->glTable;

    if (hglrc)
    {
        if (!(ctx = opengl_context_from_handle( teb, hglrc, &funcs ))) return FALSE;
        if (ctx->tid && ctx->tid != tid)
        {
            RtlSetLastWin32Error( ERROR_BUSY );
            return FALSE;
        }

        if (!funcs->p_wglMakeCurrent( hdc, &ctx->base )) return FALSE;
        if (prev) prev->tid = 0;
        make_context_current( teb, funcs, hdc, hdc, hglrc, ctx );
    }
    else if (prev)
    {
        if (!funcs->p_wglMakeCurrent( 0, NULL )) return FALSE;
        prev->tid = 0;
        teb->glCurrentRC = 0;
        teb->glTable = &null_opengl_funcs;
    }
    else if (!hdc)
    {
        RtlSetLastWin32Error( ERROR_INVALID_HANDLE );
        return FALSE;
    }
    update_teb32_context( teb );
    return TRUE;
}

static void free_context( struct context *ctx )
{
    free( ctx->wow64_version );
    free( ctx->extension_array );
    free( ctx->extensions );
    free( ctx->attribs );
    free( ctx );
}

BOOL wrap_wglDeleteContext( TEB *teb, HGLRC hglrc )
{
    struct wgl_handle *ptr;
    struct context *ctx;
    DWORD tid = HandleToULong(teb->ClientId.UniqueThread);

    if (!(ptr = get_handle_ptr( hglrc ))) return FALSE;
    ctx = context_from_wgl_context( ptr->u.context );
    if (ctx->tid && ctx->tid != tid)
    {
        RtlSetLastWin32Error( ERROR_BUSY );
        return FALSE;
    }
    if (hglrc == teb->glCurrentRC) wrap_wglMakeCurrent( teb, 0, 0 );
    ptr->funcs->p_wgl_context_reset( &ctx->base, NULL, NULL, NULL );
    free_context( ctx );
    free_handle_ptr( ptr );
    return TRUE;
>>>>>>> 6ebd709 (proton_11.0-3 (GameNative fork))
}

static GLenum drawable_buffer_from_buffer( struct opengl_drawable *drawable, GLenum buffer )
{
    if (buffer == GL_NONE) return GL_NONE;
    if (buffer < GL_FRONT_LEFT || buffer > GL_AUX3) return GL_NONE;
    return drawable->buffer_map[buffer - GL_FRONT_LEFT];
}

<<<<<<< HEAD
enum buffer_mask
{
    MASK_NONE        = 0,
    MASK_FRONT_LEFT  = 1,
    MASK_FRONT_RIGHT = 2,
    MASK_BACK_LEFT   = 4,
    MASK_BACK_RIGHT  = 8,
    MASK_BACK        = MASK_BACK_LEFT | MASK_BACK_RIGHT,
    MASK_FRONT       = MASK_FRONT_LEFT | MASK_FRONT_RIGHT,
    MASK_LEFT        = MASK_FRONT_LEFT | MASK_BACK_LEFT,
    MASK_RIGHT       = MASK_FRONT_RIGHT | MASK_BACK_RIGHT,
    MASK_ALL         = MASK_FRONT | MASK_BACK,
};

static enum buffer_mask buffer_mask_from_enum( GLenum buffer )
{
    switch (buffer)
    {
    case GL_BACK:           return MASK_BACK;
    case GL_BACK_LEFT:      return MASK_BACK_LEFT;
    case GL_BACK_RIGHT:     return MASK_BACK_RIGHT;
    case GL_FRONT:          return MASK_FRONT;
    case GL_FRONT_LEFT:     return MASK_FRONT_LEFT;
    case GL_FRONT_RIGHT:    return MASK_FRONT_RIGHT;
    case GL_LEFT:           return MASK_LEFT;
    case GL_RIGHT:          return MASK_RIGHT;
    case GL_FRONT_AND_BACK: return MASK_ALL;
    default:                return MASK_NONE;
    }
}

static BOOL context_draws_front( struct opengl_context *ctx )
=======
static BOOL context_draws_front( struct context *ctx )
>>>>>>> 6ebd709 (proton_11.0-3 (GameNative fork))
{
    for (int i = 0; i < ARRAY_SIZE(ctx->draw_buffers); i++)
        if (buffer_mask_from_enum( ctx->draw_buffers[i] ) & MASK_FRONT)
            return TRUE;
    return FALSE;
}

static void flush_context( TEB *teb, void (*flush)(void) )
{
    struct opengl_drawable *read, *draw;
<<<<<<< HEAD
    struct opengl_client_context *client;
    struct opengl_context *ctx = get_current_context( teb, &read, &draw, &client );
=======
    struct context *ctx = get_current_context( teb, &read, &draw );
    HWND draw_hwnd = ctx && draw && draw->client ? draw->client->hwnd : NULL;
>>>>>>> 6ebd709 (proton_11.0-3 (GameNative fork))
    const struct opengl_funcs *funcs = teb->glTable;
    UINT flags = 0;

    if (flush && ctx && !ctx->draw_fbo && context_draws_front( ctx ) && draw->client) flags |= GL_FLUSH_PRESENT;
    if ((flags & GL_FLUSH_PRESENT) && draw->buffer_map[0] == GL_BACK_LEFT) flags |= GL_FLUSH_FORCE_SWAP;

    if (!ctx || !funcs->p_context_flush( ctx, flush, flags ))
    {
        /* default implementation: call the functions directly */
        if (flush) flush();
    }
    if (flags & GL_FLUSH_PRESENT || (ctx && !ctx->draw->client)) pop_default_fbo_buffers( teb );

    /* Drawable could've changed in p_wgl_context_flush(). */
    pop_default_fbo( teb );
    pop_default_fbo_buffers( teb );

    if (flags & GL_FLUSH_FORCE_SWAP)
    {
        GLenum mask = GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT;
        SIZE size = draw->virtual_size;

        WARN( "Front buffer rendering emulation, copying front buffer back\n" );

<<<<<<< HEAD
        if (ctx->read_fbo) funcs->p_glBindFramebuffer( GL_READ_FRAMEBUFFER, 0 );
        funcs->p_glReadBuffer( GL_FRONT_LEFT );
        funcs->p_glBlitFramebuffer( 0, 0, size.cx, size.cy, 0, 0, size.cx, size.cy, mask, GL_NEAREST );
=======
        NtUserGetClientRect( draw_hwnd, &rect, NtUserGetDpiForWindow( draw_hwnd ) );
        if (ctx->read_fbo) funcs->p_glBindFramebuffer( GL_READ_FRAMEBUFFER, 0 );
        funcs->p_glReadBuffer( GL_FRONT_LEFT );
        funcs->p_glBlitFramebuffer( 0, 0, rect.right, rect.bottom, 0, 0, rect.right, rect.bottom, mask, GL_NEAREST );
>>>>>>> 6ebd709 (proton_11.0-3 (GameNative fork))
        if (ctx->read_fbo) funcs->p_glBindFramebuffer( GL_READ_FRAMEBUFFER, ctx->read_fbo );
        else funcs->p_glReadBuffer( drawable_buffer_from_buffer( read, ctx->read_buffer ) );
    }
}

void wrap_glFinish( TEB *teb, PFN_glFinish p_glFinish )
{
<<<<<<< HEAD
    flush_context( teb, p_glFinish );
=======
    const struct opengl_funcs *funcs = teb->glTable;
    flush_context( teb, funcs->p_glFinish );
>>>>>>> 6ebd709 (proton_11.0-3 (GameNative fork))
}

void wrap_glFlush( TEB *teb, PFN_glFlush p_glFlush )
{
<<<<<<< HEAD
    flush_context( teb, p_glFlush );
=======
    const struct opengl_funcs *funcs = teb->glTable;
    flush_context( teb, funcs->p_glFlush );
>>>>>>> 6ebd709 (proton_11.0-3 (GameNative fork))
}

void wrap_glClear( TEB *teb, GLbitfield mask, PFN_glClear p_glClear )
{
    flush_context( teb, NULL );
<<<<<<< HEAD
    p_glClear( mask );
=======
    funcs->p_glClear( mask );
>>>>>>> 6ebd709 (proton_11.0-3 (GameNative fork))
}

void wrap_glDrawPixels( TEB *teb, GLsizei width, GLsizei height, GLenum format, GLenum type, const void *pixels, PFN_glDrawPixels p_glDrawPixels )
{
    flush_context( teb, NULL );
<<<<<<< HEAD
    p_glDrawPixels( width, height, format, type, pixels );
=======
    funcs->p_glDrawPixels( width, height, format, type, pixels );
>>>>>>> 6ebd709 (proton_11.0-3 (GameNative fork))
}

void wrap_glReadPixels( TEB *teb, GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, void *pixels, PFN_glReadPixels p_glReadPixels )
{
    flush_context( teb, NULL );
    p_glReadPixels( x, y, width, height, format, type, pixels );
}

void wrap_glReadnPixels( TEB *teb, GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type,
                         GLsizei buf_size, void *pixels, PFN_glReadnPixels p_glReadnPixels )
{
    flush_context( teb, NULL );
<<<<<<< HEAD
    p_glReadnPixels( x, y, width, height, format, type, buf_size, pixels );
}

void wrap_glViewport( TEB *teb, GLint x, GLint y, GLsizei width, GLsizei height, PFN_glViewport p_glViewport )
{
    flush_context( teb, NULL );
    p_glViewport( x, y, width, height );
=======
    funcs->p_glViewport( x, y, width, height );
>>>>>>> 6ebd709 (proton_11.0-3 (GameNative fork))
}

BOOL wrap_wglSwapBuffers( TEB *teb, HDC hdc )
{
    const struct opengl_funcs *funcs = get_dc_funcs( hdc );
    BOOL ret;

<<<<<<< HEAD
    if (!funcs->p_wglSwapBuffers) return FALSE;

=======
>>>>>>> 6ebd709 (proton_11.0-3 (GameNative fork))
    if (!(ret = funcs->p_wglSwapBuffers( hdc )))
    {
        /* default implementation: implicitly flush the context */
        flush_context( teb, funcs->p_glFlush );
    }
    else
    {
        /* Drawable could've changed in p_wglSwapBuffers(). */
        pop_default_fbo( teb );
        pop_default_fbo_buffers( teb );
    }

    pop_default_fbo_buffers( teb );
    return ret;
}

HGLRC wrap_wglCreateContextAttribsARB( TEB *teb, HDC hdc, HGLRC client_shared, const int *attribs, HGLRC client_context )
{
<<<<<<< HEAD
    struct opengl_context *context, *shared = opengl_context_from_handle( client_shared );
=======
    const struct opengl_funcs *src_funcs, *dst_funcs;
    struct context *src, *dst;
    BOOL ret = FALSE;

    if (!(src = opengl_context_from_handle( teb, hglrcSrc, &src_funcs ))) return FALSE;
    if (!(dst = opengl_context_from_handle( teb, hglrcDst, &dst_funcs ))) return FALSE;
    if (src_funcs != dst_funcs) RtlSetLastWin32Error( ERROR_INVALID_HANDLE );
    else if ((ret = dst->used != -1)) dst->share = hglrcSrc;
    else FIXME( "Unsupported attributes on context %p/%p\n", hglrcDst, dst );

    return ret;
}

BOOL wrap_wglBindTexImageARB( TEB *teb, HPBUFFERARB handle, int buffer )
{
    const struct opengl_funcs *funcs;
    struct wgl_pbuffer *pbuffer;
    if (!(pbuffer = wgl_pbuffer_from_handle( handle, &funcs ))) return FALSE;
    return funcs->p_wglBindTexImageARB( pbuffer, buffer );
}

static const int *get_compat_attribs( const int *attribs )
{
    static const int compat_attribs[] =
    {
        WGL_CONTEXT_PROFILE_MASK_ARB, WGL_CONTEXT_COMPATIBILITY_PROFILE_BIT_ARB,
        0, 0,
    };
    static int cached = -1;
    const char *sgi;

    if (cached == -1) cached = (sgi = getenv( "SteamGameId" )) && !strcmp( sgi, "2462810");
    return cached ? compat_attribs : attribs;
}

HGLRC wrap_wglCreateContextAttribsARB( TEB *teb, HDC hdc, HGLRC share, const int *attribs )
{
    HGLRC ret = 0;
    struct context *context, *share_ctx = NULL;
    const struct opengl_funcs *funcs = get_dc_funcs( hdc ), *share_funcs;

    if (!funcs)
    {
        RtlSetLastWin32Error( ERROR_DC_NOT_FOUND );
        return 0;
    }
    if (share && !(share_ctx = opengl_context_from_handle( teb, share, &share_funcs )))
    {
        RtlSetLastWin32Error( ERROR_INVALID_OPERATION );
        return 0;
    }

    attribs = get_compat_attribs( attribs );

    if ((context = calloc( 1, sizeof(*context) )))
    {
        context->hdc = hdc;
        context->share = (HGLRC)-1; /* initial shared context */
        context->attribs = memdup_attribs( attribs );
        if (is_win64 && is_wow64())
        {
            if (share_ctx)
            {
                context->buffers = share_ctx->buffers;
                context->buffers->ref++;
            }
            else if (!(context->buffers = malloc( sizeof(*context->buffers ))))
            {
                free_context( context );
                return 0;
            }
            else
            {
                context->buffers->ref = 1;
                context->buffers->vk_device = NULL;
                rb_init( &context->buffers->map, compare_buffer_name );
            }
        }
        if (!(funcs->p_wgl_context_reset( &context->base, hdc, share_ctx ? &share_ctx->base : NULL, attribs ))) free_context( context );
        else if (!(ret = alloc_handle( HANDLE_CONTEXT, funcs, context )))
        {
            funcs->p_wgl_context_reset( &context->base, NULL, NULL, NULL );
            free_context( context );
        }
    }
    return ret;
}

HGLRC wrap_wglCreateContext( TEB *teb, HDC hdc )
{
    static const int attribs[] =
    {
        WGL_CONTEXT_PROFILE_MASK_ARB, WGL_CONTEXT_COMPATIBILITY_PROFILE_BIT_ARB,
        0, 0,
    };

    return wrap_wglCreateContextAttribsARB( teb, hdc, NULL, attribs );
}

HPBUFFERARB wrap_wglCreatePbufferARB( TEB *teb, HDC hdc, int format, int width, int height, const int *attribs )
{
    HPBUFFERARB ret;
    struct wgl_pbuffer *pbuffer;
>>>>>>> 6ebd709 (proton_11.0-3 (GameNative fork))
    const struct opengl_funcs *funcs = get_dc_funcs( hdc );

    if (!funcs->p_context_create) return 0;

    if (!(context = funcs->p_context_create( hdc, shared, attribs ))) return 0;
    opengl_client_context_init( client_context, context, funcs );
    context->client_context = client_context;

    return client_context;
}

NTSTATUS set_root_context( void *args )
{
    const struct opengl_funcs *funcs = __wine_get_opengl_driver( WINE_OPENGL_DRIVER_VERSION );
    struct set_root_context_params *params = args;
    struct opengl_context *root = (struct opengl_context *)(UINT_PTR)params->root_context;
    TEB *teb = params->teb;

    funcs->p_set_root_context( root );
    teb->glTable = root || teb->glContext ? (void *)funcs : (void *)&null_opengl_funcs;

    return STATUS_SUCCESS;
}

BOOL wrap_wglMakeContextCurrentARB( TEB *teb, HDC draw_hdc, HDC read_hdc, HGLRC client_context )
{
    struct opengl_client_context *client;
    struct opengl_context *ctx;

    if (client_context)
    {
        const struct opengl_funcs *funcs = get_context_funcs( client_context );
        if (!(client = opengl_client_context_from_client( client_context ))) return FALSE;
        if (!(ctx = opengl_context_from_handle( client_context ))) return FALSE;
        if (!funcs->p_make_current( draw_hdc, read_hdc, ctx )) return FALSE;
        teb->glReserved1[0] = draw_hdc;
        teb->glReserved1[1] = read_hdc;
        teb->glTable = (void *)funcs;
        if (!client->initialized) init_client_context( teb, client, ctx );
        pop_default_fbo_buffers( teb );
    }
    else
    {
        const struct opengl_funcs *funcs = __wine_get_opengl_driver( WINE_OPENGL_DRIVER_VERSION );
        if (!funcs->p_make_current( NULL, NULL, NULL )) return FALSE;
        teb->glTable = (void *)&null_opengl_funcs;
    }

    return TRUE;
}

HPBUFFERARB wrap_wglCreatePbufferARB( TEB *teb, HDC hdc, int format, int width, int height, const int *attribs, HPBUFFERARB client_pbuffer )
{
    const struct opengl_funcs *funcs = get_dc_funcs( hdc );
    SIZE size = { .cx = width, .cy = height };
    if (!funcs->p_pbuffer_create( hdc, format, size, attribs, client_pbuffer )) return 0;
    return client_pbuffer;
}

static void gl_debug_message_callback( GLenum source, GLenum type, GLuint id, GLenum severity,
                                       GLsizei length, const GLchar *message, const void *user )
{
    struct gl_debug_message_callback_params *params;
    void *ret_ptr;
    ULONG ret_len;
    struct opengl_client_context *client = (struct opengl_client_context *)user;
    UINT len = strlen( message ) + 1, size;

    if (!client->debug_callback) return;
    if (!NtCurrentTeb())
    {
        fprintf( stderr, "msg:gl_debug_message_callback called from native thread, severity %#x, message \"%.*s\".\n",
                 severity, length, message );
        return;
    }

    size = offsetof(struct gl_debug_message_callback_params, message[len] );
    if (!(params = malloc( size ))) return;
    params->dispatch.callback = call_gl_debug_message_callback;
    params->debug_callback = client->debug_callback;
    params->debug_user = client->debug_user;
    params->source = source;
    params->type = type;
    params->id = id;
    params->severity = severity;
    params->length = length;
    memcpy( params->message, message, len );

    KeUserDispatchCallback( &params->dispatch, size, &ret_ptr, &ret_len );
    free( params );
}

void wrap_glDebugMessageCallback( TEB *teb, GLDEBUGPROC callback, const void *user, PFN_glDebugMessageCallback p_glDebugMessageCallback )
{
    struct opengl_client_context *client;

    if (!get_current_context( teb, NULL, NULL, &client )) return;
    client->debug_callback = (UINT_PTR)callback;
    client->debug_user     = (UINT_PTR)user;
    p_glDebugMessageCallback( gl_debug_message_callback, client );
}

void wrap_glDebugMessageCallbackAMD( TEB *teb, GLDEBUGPROCAMD callback, void *user, PFN_glDebugMessageCallbackAMD p_glDebugMessageCallbackAMD )
{
    struct opengl_client_context *client;

    if (!get_current_context( teb, NULL, NULL, &client )) return;
    client->debug_callback = (UINT_PTR)callback;
    client->debug_user     = (UINT_PTR)user;
    p_glDebugMessageCallbackAMD( gl_debug_message_callback, client );
}

void set_current_fbo( TEB *teb, GLenum target, GLuint fbo )
{
    struct opengl_context *ctx;

    if (!(ctx = get_current_context( teb, NULL, NULL, NULL ))) return;
    if (target == GL_FRAMEBUFFER) ctx->draw_fbo = ctx->read_fbo = fbo;
    if (target == GL_DRAW_FRAMEBUFFER) ctx->draw_fbo = fbo;
    if (target == GL_READ_FRAMEBUFFER) ctx->read_fbo = fbo;
}

GLuint get_default_fbo( TEB *teb, GLenum target )
{
    struct opengl_drawable *draw, *read;
    struct opengl_context *ctx;

    if (!(ctx = get_current_context( teb, &draw, &read, NULL ))) return 0;
    if (target == GL_FRAMEBUFFER) return draw->draw_fbo;
    if (target == GL_DRAW_FRAMEBUFFER) return draw->draw_fbo;
    if (target == GL_READ_FRAMEBUFFER) return read->read_fbo;
    return 0;
}

void push_default_fbo( TEB *teb )
{
    const struct opengl_funcs *funcs = teb->glTable;
    struct opengl_drawable *draw, *read;
    struct opengl_context *ctx;

    if (!(ctx = get_current_context( teb, &draw, &read, NULL ))) return;
    if (!ctx->draw_fbo && draw->draw_fbo) funcs->p_glBindFramebuffer( GL_DRAW_FRAMEBUFFER, 0 );
    if (!ctx->read_fbo && read->read_fbo) funcs->p_glBindFramebuffer( GL_READ_FRAMEBUFFER, 0 );
}

void pop_default_fbo( TEB *teb )
{
    const struct opengl_funcs *funcs = teb->glTable;
    struct opengl_drawable *draw, *read;
    struct opengl_context *ctx;

<<<<<<< HEAD
    if (!(ctx = get_current_context( teb, &draw, &read, NULL ))) return;
    if (!ctx->draw_fbo) funcs->p_glBindFramebuffer( GL_DRAW_FRAMEBUFFER, draw->draw_fbo );
    if (!ctx->read_fbo) funcs->p_glBindFramebuffer( GL_READ_FRAMEBUFFER, read->read_fbo );
=======
    if (!(ctx = get_current_context( teb, &draw, &read ))) return;
    if (!ctx->draw_fbo) funcs->p_glBindFramebuffer( GL_DRAW_FRAMEBUFFER, draw->draw_fbo );
    if (!ctx->read_fbo) funcs->p_glBindFramebuffer( GL_READ_FRAMEBUFFER, read->read_fbo );
    if (!ctx->has_viewport && draw->draw_fbo && draw->client)
    {
        NtUserGetClientRect( draw->client->hwnd, &rect, NtUserGetDpiForWindow( draw->client->hwnd ) );
        funcs->p_glViewport( 0, 0, rect.right, rect.bottom );
        ctx->has_viewport = GL_TRUE;
    }
>>>>>>> 6ebd709 (proton_11.0-3 (GameNative fork))
}

void resolve_default_fbo( TEB *teb )
{
<<<<<<< HEAD
    GLenum mask = GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT;
    const struct opengl_funcs *funcs = teb->glTable;
    struct opengl_drawable *drawable;
    struct opengl_context *ctx;
    GLint enabled, count = 0;
    GLenum buffers[32] = {0};
    SIZE size;

    if (!(ctx = get_current_context( teb, NULL, &drawable, NULL )) || ctx->read_fbo || !drawable) return;
    if (!drawable->draw_fbo || !drawable->read_fbo || drawable->draw_fbo == drawable->read_fbo) return;

    enabled = funcs->p_glIsEnabled( GL_FRAMEBUFFER_SRGB );
    size = drawable->virtual_size;

    /* pop_default_fbo_buffers only restores the default FBO bindings, use it to handle the annoying aliased
     * draw buffer cases, but handle the non-default FBO with simpler color buffer indexes cases here.
     */
    if (ctx->draw_fbo)
    {
        funcs->p_glGetIntegerv( GL_MAX_DRAW_BUFFERS, &count );
        if (count > ARRAY_SIZE(buffers))
        {
            FIXME( "Needs %u draw buffers\n", count );
            count = ARRAY_SIZE(buffers);
        }
        for (UINT i = 0; i < count; i++) funcs->p_glGetIntegerv( GL_DRAW_BUFFER0 + i, (GLint *)buffers + i );
    }

    funcs->p_glBindFramebuffer( GL_READ_FRAMEBUFFER, drawable->draw_fbo );
    funcs->p_glBindFramebuffer( GL_DRAW_FRAMEBUFFER, drawable->read_fbo );
    funcs->p_glReadBuffer( drawable_buffer_from_buffer( drawable, ctx->read_buffer ) );
    funcs->p_glDrawBuffer( drawable_buffer_from_buffer( drawable, ctx->read_buffer ) );

    if (drawable->srgb && !enabled) funcs->p_glEnable( GL_FRAMEBUFFER_SRGB );
    else if (!drawable->srgb && enabled) funcs->p_glDisable( GL_FRAMEBUFFER_SRGB );

    funcs->p_glBlitFramebuffer( 0, 0, size.cx, size.cy, 0, 0, size.cx, size.cy, mask, GL_NEAREST );

    if (drawable->srgb && !enabled) funcs->p_glDisable( GL_FRAMEBUFFER_SRGB );
    else if (!drawable->srgb && enabled) funcs->p_glEnable( GL_FRAMEBUFFER_SRGB );

    pop_default_fbo_buffers( teb );

    /* Restore the draw FBO and draw buffers bindings if pop_default_fbo_buffers didn't */
    if (ctx->draw_fbo)
    {
        funcs->p_glBindFramebuffer( GL_DRAW_FRAMEBUFFER, ctx->draw_fbo );
        funcs->p_glDrawBuffers( count, buffers );
=======
    GLint curr_draw_buffer, curr_read_buffer, curr_read_fbo, curr_draw_fbo;
    const struct opengl_funcs *funcs = teb->glTable;
    struct opengl_drawable *drawable;
    GLint color_encoding = 0;
    GLboolean fb_srgb;
    struct context *ctx;
    RECT rect;

    if (!(ctx = get_current_context( teb, NULL, &drawable )) || !drawable) return;

    if (!(drawable->draw_fbo && !ctx->read_fbo && drawable->read_fbo && drawable->draw_fbo != drawable->read_fbo))
        return;

    funcs->p_glGetIntegerv( GL_READ_FRAMEBUFFER_BINDING, &curr_read_fbo );
    funcs->p_glGetIntegerv( GL_DRAW_FRAMEBUFFER_BINDING, &curr_draw_fbo );
    funcs->p_glGetIntegerv( GL_READ_BUFFER, (GLint *)&curr_read_buffer );
    funcs->p_glGetIntegerv( GL_DRAW_BUFFER, (GLint *)&curr_draw_buffer );

    if (curr_read_fbo != drawable->read_fbo)
    {
        ERR( "drawable %p, Unexpected curr_read_fbo %d, drawable->read_fbo %d.\n",
             drawable, curr_read_fbo, drawable->read_fbo );
>>>>>>> 6ebd709 (proton_11.0-3 (GameNative fork))
    }
    if (!(curr_read_buffer >= GL_COLOR_ATTACHMENT0 && curr_read_buffer <= GL_COLOR_ATTACHMENT3))
    {
        ERR( "drawable %p, Unexpected read buffer %#x on default FBO.\n", drawable, curr_read_buffer );
        return;
    }

    NtUserGetClientRect( drawable->client->hwnd, &rect, NtUserGetDpiForWindow( drawable->client->hwnd ) );
    funcs->p_glBindFramebuffer( GL_READ_FRAMEBUFFER, drawable->draw_fbo );
    funcs->p_glBindFramebuffer( GL_DRAW_FRAMEBUFFER, drawable->read_fbo );
    funcs->p_glReadBuffer( curr_read_buffer );
    funcs->p_glDrawBuffer( curr_read_buffer );

    funcs->p_glGetNamedFramebufferAttachmentParameteriv( drawable->read_fbo, curr_read_buffer,
                                                         GL_FRAMEBUFFER_ATTACHMENT_COLOR_ENCODING, &color_encoding);
    fb_srgb = funcs->p_glIsEnabled( GL_FRAMEBUFFER_SRGB );
    if (color_encoding == GL_SRGB && !fb_srgb)
        funcs->p_glEnable( GL_FRAMEBUFFER_SRGB );
    else if (color_encoding != GL_SRGB && fb_srgb)
        funcs->p_glDisable( GL_FRAMEBUFFER_SRGB );
    funcs->p_glBlitFramebuffer( 0, 0, rect.right, rect.bottom, 0, 0, rect.right, rect.bottom,
                                GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT, GL_NEAREST );
    if (fb_srgb && color_encoding != GL_SRGB)
        funcs->p_glEnable( GL_FRAMEBUFFER_SRGB );
    else if (!fb_srgb && color_encoding == GL_SRGB)
        funcs->p_glDisable( GL_FRAMEBUFFER_SRGB );
    funcs->p_glBindFramebuffer( GL_READ_FRAMEBUFFER, curr_read_fbo );
    funcs->p_glBindFramebuffer( GL_DRAW_FRAMEBUFFER, curr_draw_fbo );
    funcs->p_glReadBuffer( curr_read_buffer );
    funcs->p_glDrawBuffer( curr_draw_buffer );
}

static GLenum *set_default_fbo_draw_buffers( struct opengl_context *ctx, struct opengl_drawable *draw,
                                             GLsizei count, const GLenum *src, GLenum *dst )
{
    UINT used[4] = {0};

    for (GLsizei i = 0; i < count; i++) dst[i] = GL_BACK_LEFT; /* some invalid combination */
    for (GLsizei i = 0; i < count; i++)
    {
        if ((buffer_mask_from_enum( src[i] ) & MASK_FRONT_LEFT) && used[0]++) return dst;
        if ((buffer_mask_from_enum( src[i] ) & MASK_FRONT_RIGHT) && used[1]++) return dst;
        if ((buffer_mask_from_enum( src[i] ) & MASK_BACK_LEFT) && used[2]++) return dst;
        if ((buffer_mask_from_enum( src[i] ) & MASK_BACK_RIGHT) && used[3]++) return dst;
        if (src[i] && !drawable_buffer_from_buffer( draw, src[i] )) return dst;
    }

    memset( ctx->draw_buffers, 0, sizeof(ctx->draw_buffers) );
    for (GLsizei i = 0; i < count; i++)
    {
        dst[i] = drawable_buffer_from_buffer( draw, src[i] );
        if (i >= ARRAY_SIZE(ctx->draw_buffers)) FIXME( "Needs %u draw buffers\n", i );
        else ctx->draw_buffers[i] = src[i];
    }

    ctx->draw_buffer_count = count;
    return dst;
}

<<<<<<< HEAD
void wrap_glDrawBuffers( TEB *teb, GLsizei n, const GLenum *bufs, PFN_glDrawBuffers p_glDrawBuffers )
=======
static void pop_default_fbo_buffers( TEB *teb )
{
    const struct opengl_funcs *funcs = teb->glTable;
    struct opengl_drawable *draw, *read;
    GLenum dst[MAX_DRAW_BUFFERS], buf;
    struct context *ctx;
    unsigned int i, n;
    BOOL change = FALSE;

    if (!(ctx = get_current_context( teb, &draw, &read ))) return;
    if (!funcs->p_glDrawBuffers)
    {
        void **func_ptr = (void **)&funcs->p_glDrawBuffers;
        *func_ptr = funcs->p_wglGetProcAddress( "glDrawBuffers" );
        if (!*func_ptr) ERR( "glDrawBuffers not found.\n" );
    }
    if (!funcs->p_glReadBuffer)
    {
        void **func_ptr = (void **)&funcs->p_glReadBuffer;
        *func_ptr = funcs->p_wglGetProcAddress( "glReadBuffer" );
        if (!*func_ptr) ERR( "glReadBuffer not found.\n" );
    }
    if (!ctx->draw_fbo)
    {
        funcs->p_glGetIntegerv( GL_MAX_DRAW_BUFFERS, (GLint *)&n );
        n = min( n, MAX_DRAW_BUFFERS );
        for (i = 0; i < n; ++i)
        {
            dst[i] = drawable_buffer_from_buffer( draw, ctx->color_buffer.draw_buffers[i] );
            funcs->p_glGetIntegerv( GL_DRAW_BUFFER0 + i, (GLint *)&buf );
            if (!dst[i]) dst[i] = buf;
            if (dst[i] != buf) change = TRUE;
        }
        if (change) funcs->p_glDrawBuffers( n, dst );
    }
    if (!ctx->read_fbo && (buf = drawable_buffer_from_buffer( read, ctx->pixel_mode.read_buffer )))
        funcs->p_glReadBuffer( buf );
}

void wrap_glDrawBuffers( TEB *teb, GLsizei n, const GLenum *bufs )
>>>>>>> 6ebd709 (proton_11.0-3 (GameNative fork))
{
    struct opengl_drawable *draw;
    struct opengl_context *ctx;
    GLenum buffer[ARRAY_SIZE(ctx->draw_buffers)];

    if ((ctx = get_current_context( teb, &draw, NULL, NULL )) && !ctx->draw_fbo)
        bufs = set_default_fbo_draw_buffers( ctx, draw, n, bufs, buffer );

    p_glDrawBuffers( n, bufs );
}

void wrap_glFramebufferDrawBuffersEXT( TEB *teb, GLuint fbo, GLsizei n, const GLenum *bufs, PFN_glFramebufferDrawBuffersEXT p_glFramebufferDrawBuffersEXT )
{
    struct opengl_drawable *draw;
    struct opengl_context *ctx;
    GLenum buffer[ARRAY_SIZE(ctx->draw_buffers)];

    if ((ctx = get_current_context( teb, &draw, NULL, NULL )) && !fbo)
        bufs = set_default_fbo_draw_buffers( ctx, draw, n, bufs, buffer );

    p_glFramebufferDrawBuffersEXT( fbo, n, bufs );
}

void wrap_glNamedFramebufferDrawBuffers( TEB *teb, GLuint fbo, GLsizei n, const GLenum *bufs, PFN_glNamedFramebufferDrawBuffers p_glNamedFramebufferDrawBuffers )
{
    struct opengl_drawable *draw;
    struct opengl_context *ctx;
    GLenum buffer[ARRAY_SIZE(ctx->draw_buffers)];

    if ((ctx = get_current_context( teb, &draw, NULL, NULL )) && !fbo)
        bufs = set_default_fbo_draw_buffers( ctx, draw, n, bufs, buffer );

    p_glNamedFramebufferDrawBuffers( fbo, n, bufs );
}

static GLenum set_default_fbo_draw_buffer( struct opengl_context *ctx, struct opengl_drawable *draw, GLint src )
{
    GLenum dst = drawable_buffer_from_buffer( draw, src );
    if (src && !dst)
    {
        WARN( "Invalid draw buffer %#x for context %p\n", src, ctx );
        return src;
    }
    memset( ctx->draw_buffers, 0, sizeof(ctx->draw_buffers) );
    ctx->draw_buffers[0] = src;
    ctx->draw_buffer_count = 0;
    return dst;
}

void wrap_glDrawBuffer( TEB *teb, GLenum buf, PFN_glDrawBuffer p_glDrawBuffer )
{
    struct opengl_drawable *draw;
    struct opengl_context *ctx;

    if ((ctx = get_current_context( teb, &draw, NULL, NULL )) && !ctx->draw_fbo)
        buf = set_default_fbo_draw_buffer( ctx, draw, buf );

    p_glDrawBuffer( buf );
}

void wrap_glFramebufferDrawBufferEXT( TEB *teb, GLuint fbo, GLenum mode, PFN_glFramebufferDrawBufferEXT p_glFramebufferDrawBufferEXT )
{
    struct opengl_drawable *draw;
    struct opengl_context *ctx;

    if ((ctx = get_current_context( teb, &draw, NULL, NULL )) && !fbo)
        mode = set_default_fbo_draw_buffer( ctx, draw, mode );

    p_glFramebufferDrawBufferEXT( fbo, mode );
}

void wrap_glNamedFramebufferDrawBuffer( TEB *teb, GLuint fbo, GLenum buf, PFN_glNamedFramebufferDrawBuffer p_glNamedFramebufferDrawBuffer )
{
    struct opengl_drawable *draw;
    struct opengl_context *ctx;

    if ((ctx = get_current_context( teb, &draw, NULL, NULL )) && !fbo)
        buf = set_default_fbo_draw_buffer( ctx, draw, buf );

    p_glNamedFramebufferDrawBuffer( fbo, buf );
}

static GLenum set_default_fbo_read_buffer( struct opengl_context *ctx, struct opengl_drawable *read, GLint src )
{
    GLenum dst = drawable_buffer_from_buffer( read, src );
    if (src && !dst)
    {
        WARN( "Invalid read buffer %#x for context %p\n", src, ctx );
        return src;
    }
    ctx->read_buffer = src;
    return dst;
}

void wrap_glReadBuffer( TEB *teb, GLenum src, PFN_glReadBuffer p_glReadBuffer )
{
    struct opengl_drawable *read;
    struct opengl_context *ctx;

    if ((ctx = get_current_context( teb, NULL, &read, NULL )) && !ctx->read_fbo)
        src = set_default_fbo_read_buffer( ctx, read, src );

    p_glReadBuffer( src );
}

void wrap_glFramebufferReadBufferEXT( TEB *teb, GLuint fbo, GLenum mode, PFN_glFramebufferReadBufferEXT p_glFramebufferReadBufferEXT )
{
    struct opengl_drawable *read;
    struct opengl_context *ctx;

    if ((ctx = get_current_context( teb, NULL, &read, NULL )) && !fbo)
        mode = set_default_fbo_read_buffer( ctx, read, mode );

    p_glFramebufferReadBufferEXT( fbo, mode );
}

void wrap_glNamedFramebufferReadBuffer( TEB *teb, GLuint fbo, GLenum src, PFN_glNamedFramebufferReadBuffer p_glNamedFramebufferReadBuffer )
{
    struct opengl_drawable *read;
    struct opengl_context *ctx;

    if ((ctx = get_current_context( teb, NULL, &read, NULL )) && !fbo)
        src = set_default_fbo_read_buffer( ctx, read, src );

    p_glNamedFramebufferReadBuffer( fbo, src );
}

<<<<<<< HEAD
void wrap_glGetIntegerv( TEB *teb, GLenum pname, GLint *data, PFN_glGetIntegerv p_glGetIntegerv )
=======
void wrap_glBlitNamedFramebuffer( TEB *teb, GLuint readFramebuffer, GLuint drawFramebuffer, GLint srcX0, GLint srcY0,
                                  GLint srcX1, GLint srcY1, GLint dstX0, GLint dstY0, GLint dstX1, GLint dstY1,
                                  GLbitfield mask, GLenum filter )
{
    const struct opengl_funcs *funcs = teb->glTable;
    struct opengl_drawable *read;
    struct context *ctx;
    GLenum buf;

    if (!drawFramebuffer) drawFramebuffer = get_default_fbo( teb, GL_DRAW_FRAMEBUFFER );
    if (!readFramebuffer && (ctx = get_current_context( teb, NULL, &read ))
        && read->draw_fbo)
    {
        /* Use draw_fbo for read framebuffer, read_fbo is stale and resolve is not needed. */
        readFramebuffer = read->draw_fbo;
        if (read->draw_fbo != read->read_fbo)
        {
            if (!funcs->p_glNamedFramebufferReadBuffer)
            {
                void **func_ptr = (void **)&funcs->p_glNamedFramebufferReadBuffer;
                *func_ptr = funcs->p_wglGetProcAddress( "glNamedFramebufferReadBuffer" );
            }
            /* ctx->pixel_mode.read_buffer always corresponds to default FBO and not the current FBO, so it can
             * be used here. Don't need to restore read buffer on draw_fbo (which is distinct from read_fbo). */
            if ((buf = drawable_buffer_from_buffer( read, ctx->pixel_mode.read_buffer )))
                funcs->p_glNamedFramebufferReadBuffer( readFramebuffer, buf );
        }
    }
    funcs->p_glBlitNamedFramebuffer( readFramebuffer, drawFramebuffer, srcX0, srcY0, srcX1, srcY1,
                                     dstX0, dstY0, dstX1, dstY1, mask, filter );
}

void wrap_glBlitFramebuffer( TEB *teb, GLint srcX0, GLint srcY0, GLint srcX1, GLint srcY1, GLint dstX0, GLint dstY0,
                             GLint dstX1, GLint dstY1, GLbitfield mask, GLenum filter )
{
    const struct opengl_funcs *funcs = teb->glTable;
    struct opengl_drawable *read = NULL;
    struct context *ctx;
    GLenum buf;

    if ((ctx = get_current_context( teb, NULL, &read )) && !ctx->read_fbo && read->draw_fbo != read->read_fbo)
    {
        /* Blit directlty from read->draw_fbo, read_fbo is stale and resolve is not needed. */
        funcs->p_glBindFramebuffer( GL_READ_FRAMEBUFFER, read->draw_fbo );
        if (!funcs->p_glReadBuffer)
        {
            void **func_ptr = (void **)&funcs->p_glReadBuffer;
            *func_ptr = funcs->p_wglGetProcAddress( "glReadBuffer" );
        }
        if ((buf = drawable_buffer_from_buffer( read, ctx->pixel_mode.read_buffer )))
            funcs->p_glReadBuffer( buf );
    }
    funcs->p_glBlitFramebuffer( srcX0, srcY0, srcX1, srcY1, dstX0, dstY0, dstX1, dstY1, mask, filter );
    if (ctx && !ctx->read_fbo && read->draw_fbo != read->read_fbo)
        funcs->p_glBindFramebuffer( GL_READ_FRAMEBUFFER, read->read_fbo );
}

void wrap_glBlitFramebufferEXT( TEB *teb, GLint srcX0, GLint srcY0, GLint srcX1, GLint srcY1, GLint dstX0, GLint dstY0,
                             GLint dstX1, GLint dstY1, GLbitfield mask, GLenum filter )
{
    const struct opengl_funcs *funcs = teb->glTable;
    struct opengl_drawable *read = NULL;
    struct context *ctx;
    GLenum buf;

    if ((ctx = get_current_context( teb, NULL, &read )) && !ctx->read_fbo && read->draw_fbo != read->read_fbo)
    {
        /* Blit directlty from read->draw_fbo, read_fbo is stale and resolve is not needed. */
        funcs->p_glBindFramebuffer( GL_READ_FRAMEBUFFER, read->draw_fbo );
        if (!funcs->p_glReadBuffer)
        {
            void **func_ptr = (void **)&funcs->p_glReadBuffer;
            *func_ptr = funcs->p_wglGetProcAddress( "glReadBuffer" );
        }
        if ((buf = drawable_buffer_from_buffer( read, ctx->pixel_mode.read_buffer )))
            funcs->p_glReadBuffer( buf );
    }
    funcs->p_glBlitFramebufferEXT( srcX0, srcY0, srcX1, srcY1, dstX0, dstY0, dstX1, dstY1, mask, filter );
    if (ctx && !ctx->read_fbo && read->draw_fbo != read->read_fbo)
        funcs->p_glBindFramebuffer( GL_READ_FRAMEBUFFER, read->read_fbo );
}

void wrap_glGetIntegerv( TEB *teb, GLenum pname, GLint *data )
>>>>>>> 6ebd709 (proton_11.0-3 (GameNative fork))
{
    if (get_integer( teb, pname, data )) return;
    else p_glGetIntegerv( pname, data );
}

void wrap_glGetBooleanv( TEB *teb, GLenum pname, GLboolean *data, PFN_glGetBooleanv p_glGetBooleanv )
{
    GLint value;
    if (get_integer( teb, pname, &value )) *data = !!value;
    else p_glGetBooleanv( pname, data );
}

void wrap_glGetDoublev( TEB *teb, GLenum pname, GLdouble *data, PFN_glGetDoublev p_glGetDoublev )
{
    GLint value;
    if (get_integer( teb, pname, &value )) *data = value;
    else p_glGetDoublev( pname, data );
}

void wrap_glGetFloatv( TEB *teb, GLenum pname, GLfloat *data, PFN_glGetFloatv p_glGetFloatv )
{
    GLint value;
    if (get_integer( teb, pname, &value )) *data = value;
    else p_glGetFloatv( pname, data );
}

void wrap_glGetInteger64v( TEB *teb, GLenum pname, GLint64 *data, PFN_glGetInteger64v p_glGetInteger64v )
{
    GLint value;
    if (get_integer( teb, pname, &value )) *data = value;
    else p_glGetInteger64v( pname, data );
}

void wrap_glGetFramebufferParameteriv( TEB *teb, GLenum target, GLenum pname, GLint *params, PFN_glGetFramebufferParameteriv p_glGetFramebufferParameteriv )
{
    struct opengl_drawable *draw, *read;
    struct opengl_context *ctx;

    if ((ctx = get_current_context( teb, &draw, &read, NULL )) && get_target_fbo_integer( ctx, draw, read, target, pname, params )) return;
    p_glGetFramebufferParameteriv( target, pname, params );
}

void wrap_glGetFramebufferParameterivEXT( TEB *teb, GLuint fbo, GLenum pname, GLint *params, PFN_glGetFramebufferParameterivEXT p_glGetFramebufferParameterivEXT )
{
    struct opengl_drawable *draw, *read;
    struct opengl_context *ctx;

    if ((ctx = get_current_context( teb, &draw, &read, NULL )) && !fbo)
    {
        if (get_named_fbo_integer( ctx, draw, read, fbo, pname, params )) return;
        fbo = draw->draw_fbo;
    }

    p_glGetFramebufferParameterivEXT( fbo, pname, params );
}

GLenum wrap_glGetError( TEB *teb, PFN_glGetError p_glGetError )
{
    struct opengl_client_context *client;
    GLenum error, wrapped;

    if (!get_current_context( teb, NULL, NULL, &client )) return GL_INVALID_OPERATION;
    error = p_glGetError();
    wrapped = client->last_error;
    client->last_error = GL_NO_ERROR;
    return wrapped ? wrapped : error;
}

GLsync wrap_glCreateSyncFromCLeventARB( TEB *teb, struct _cl_context *context, struct _cl_event *event, GLbitfield flags, GLsync client_sync, PFN_glCreateSyncFromCLeventARB p_glCreateSyncFromCLeventARB )
{
    GLsync sync;

    FIXME( "stub!\n" );

    if (!(sync = p_glCreateSyncFromCLeventARB( context, event, flags ))) return NULL;
    client_sync->unix_handle = (UINT_PTR)sync;

    return client_sync;
}

GLsync wrap_glFenceSync( TEB *teb, GLenum condition, GLbitfield flags, GLsync client_sync, PFN_glFenceSync p_glFenceSync )
{
    GLsync sync;

    TRACE( "condition %#x, flags %#x, client_sync %p\n", condition, flags, client_sync );

    if (!(sync = p_glFenceSync( condition, flags ))) return NULL;
    client_sync->unix_handle = (UINT_PTR)sync;

    return client_sync;
}

GLsync wrap_glImportSyncEXT( TEB *teb, GLenum external_sync_type, GLintptr external_sync, GLbitfield flags, GLsync client_sync, PFN_glImportSyncEXT p_glImportSyncEXT )
{
    GLsync sync;

    FIXME( "stub!\n" );

    if (!(sync = p_glImportSyncEXT( external_sync_type, external_sync, flags ))) return NULL;
    client_sync->unix_handle = (UINT_PTR)sync;

    return client_sync;
}

NTSTATUS process_attach( void *args )
{
    struct process_attach_params *params = args;
    call_gl_debug_message_callback = params->call_gl_debug_message_callback;
    if (is_win64 && is_wow64())
    {
        SYSTEM_BASIC_INFORMATION info;

        NtQuerySystemInformation( SystemEmulationBasicInformation, &info, sizeof(info), NULL );
        zero_bits = (ULONG_PTR)info.HighestUserAddress | 0x7fffffff;
    }

    qsort( context_attributes, ARRAY_SIZE(context_attributes), sizeof(*context_attributes), compare_context_attributes );
    return STATUS_SUCCESS;
}

NTSTATUS thread_attach( void *args )
{
    TEB *teb = args;
    teb->glTable = &null_opengl_funcs;
    return STATUS_SUCCESS;
}

NTSTATUS process_detach( void *args )
{
    struct vk_device *vk_device;
    struct buffer *buffer;
    void *next;

    RB_FOR_EACH_ENTRY_DESTRUCTOR( buffer, next, &buffers.map, struct buffer, entry )
    {
        WARN( "Leaked buffer %p\n", buffer );
        free_buffer( NULL, buffer );
    }
    RB_FOR_EACH_ENTRY_DESTRUCTOR( vk_device, next, &vk_devices, struct vk_device, entry )
    {
        if (vk_device->vk_device) vk_device->p_vkDestroyDevice( vk_device->vk_device, NULL );
        free( vk_device );
    }
    rb_destroy( &vk_devices, NULL, NULL );
    if (vk_instance)
    {
        p_vkDestroyInstance( vk_instance, NULL );
        vk_instance = NULL;
    }
    vk_funcs = NULL;
    return STATUS_SUCCESS;
}

NTSTATUS thread_detach( void *args )
{
    return STATUS_SUCCESS;
}

NTSTATUS get_pixel_formats( void *args )
{
    struct get_pixel_formats_params *params = args;
    const struct opengl_funcs *funcs = get_dc_funcs( params->hdc );
    if (!funcs || !funcs->p_get_pixel_formats) return STATUS_NOT_IMPLEMENTED;
    funcs->p_get_pixel_formats( params->formats, params->max_formats,
                                    &params->num_formats, &params->num_onscreen_formats );
    return STATUS_SUCCESS;
}

#ifdef _WIN64

static pthread_mutex_t wgl_lock = PTHREAD_MUTEX_INITIALIZER;

NTSTATUS return_wow64_string( const void *str, PTR32 *wow64_str )
{
    struct opengl_wow64_str *ret = CONTAINING_RECORD( UlongToPtr( *wow64_str ), struct opengl_wow64_str, ptr );
    SIZE_T max = ret->len;

    if (!str)
    {
        *wow64_str = 0;
        return STATUS_SUCCESS;
    }

    ret->len = strlen( str ) + 1;
    if (ret->len > max) return STATUS_BUFFER_TOO_SMALL;

    memcpy( ret->ptr, str, ret->len );
    return STATUS_SUCCESS;
}

static GLuint get_target_name( TEB *teb, GLenum target )
{
    const struct opengl_funcs *funcs = teb->glTable;
    GLenum binding_name;
    GLint name = 0;

    switch (target)
    {
    case GL_ARRAY_BUFFER: binding_name = GL_ARRAY_BUFFER_BINDING; break;
    case GL_ATOMIC_COUNTER_BUFFER: binding_name = GL_ATOMIC_COUNTER_BUFFER_BINDING; break;
    case GL_COPY_READ_BUFFER: binding_name = GL_COPY_READ_BUFFER_BINDING; break;
    case GL_COPY_WRITE_BUFFER: binding_name = GL_COPY_WRITE_BUFFER_BINDING; break;
    case GL_DISPATCH_INDIRECT_BUFFER: binding_name = GL_DISPATCH_INDIRECT_BUFFER_BINDING; break;
    case GL_DRAW_INDIRECT_BUFFER: binding_name = GL_DRAW_INDIRECT_BUFFER_BINDING; break;
    case GL_ELEMENT_ARRAY_BUFFER: binding_name = GL_ELEMENT_ARRAY_BUFFER_BINDING; break;
    case GL_PIXEL_PACK_BUFFER: binding_name = GL_PIXEL_PACK_BUFFER_BINDING; break;
    case GL_PIXEL_UNPACK_BUFFER: binding_name = GL_PIXEL_UNPACK_BUFFER_BINDING; break;
    case GL_QUERY_BUFFER: binding_name = GL_QUERY_BUFFER_BINDING; break;
    case GL_SHADER_STORAGE_BUFFER: binding_name = GL_SHADER_STORAGE_BUFFER_BINDING; break;
    case GL_TEXTURE_BUFFER: binding_name = GL_TEXTURE_BUFFER_BINDING; break;
    case GL_TRANSFORM_FEEDBACK_BUFFER: binding_name = GL_TRANSFORM_FEEDBACK_BUFFER_BINDING; break;
    case GL_UNIFORM_BUFFER: binding_name = GL_UNIFORM_BUFFER_BINDING; break;
    default:
        FIXME( "unknown target %x\n", target );
        return 0;
    };

    funcs->p_glGetIntegerv( binding_name, &name );
    return name;
}

/* wgl_lock must be held */
static struct buffer *set_buffer_storage( GLuint name, struct buffer *buffer )
{
    struct rb_entry *entry;
    assert( !buffer || buffer->name == name );
    if ((entry = rb_get( &buffers.map, &name ))) rb_remove( &buffers.map, entry );
    if (buffer) rb_put( &buffers.map, &buffer->name, &buffer->entry );
    return entry ? RB_ENTRY_VALUE( entry, struct buffer, entry ) : NULL;
}

static struct buffer *set_named_buffer_storage( TEB *teb, GLuint name, struct buffer *buffer )
{
    struct buffer *previous;
    pthread_mutex_lock( &wgl_lock );
    previous = set_buffer_storage( name, buffer );
    pthread_mutex_unlock( &wgl_lock );
    return previous;
}

static struct buffer *get_named_buffer_storage( TEB *teb, GLuint name )
{
    struct rb_entry *entry;
    pthread_mutex_lock( &wgl_lock );
    entry = rb_get( &buffers.map, &name );
    pthread_mutex_unlock( &wgl_lock );
    return entry ? RB_ENTRY_VALUE( entry, struct buffer, entry ) : NULL;
}

static struct buffer *set_target_buffer_storage( TEB *teb, GLenum target, struct buffer *buffer )
{
    GLuint name = get_target_name( teb, target );
    return name ? set_named_buffer_storage( teb, name, buffer ) : NULL;
}

static struct buffer *get_target_buffer_storage( TEB *teb, GLenum target )
{
    GLuint name = get_target_name( teb, target );
    return name ? get_named_buffer_storage( teb, name ) : NULL;
}

static BOOL use_driver_buffer_map( struct buffer *buffer )
{
    return !buffer || (!buffer->vk_memory && !buffer->pinned);
}

static BOOL buffer_vm_alloc( TEB *teb, struct buffer *buffer, SIZE_T size )
{
    if (buffer->vm_size >= size) return TRUE;
    if (buffer->vm_ptr)
    {
        NtFreeVirtualMemory( GetCurrentProcess(), &buffer->vm_ptr, &buffer->vm_size, MEM_RELEASE );
        buffer->vm_ptr = NULL;
        buffer->vm_size = 0;
    }
    if (NtAllocateVirtualMemory( GetCurrentProcess(), &buffer->vm_ptr, zero_bits, &size,
                                 MEM_COMMIT, PAGE_READWRITE ))
    {
        ERR("NtAllocateVirtualMemory failed\n");
        set_gl_error( teb, GL_OUT_OF_MEMORY );
        return FALSE;
    }
    buffer->vm_size = size;
    return TRUE;
}

static void flush_buffer( TEB *teb, struct buffer *buffer, size_t offset, size_t length )
{
    VkMappedMemoryRange memory_range =
    {
        .sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE,
        .memory = buffer->vk_memory,
        .offset = (char *)buffer->map_ptr - (char *)buffer->host_ptr + offset,
        .size = length,
    };
    VkResult vr;

    if (!buffer->vk_memory) return;

    vr = buffer->vk_device->p_vkFlushMappedMemoryRanges( buffer->vk_device->vk_device, 1, &memory_range );
    if (vr) ERR( "vkFlushMappedMemoryRanges failed: %x\n", vr );
}

static int find_vk_memory_type( struct vk_device *vk_device, uint32_t flags, uint32_t mask )
{
    uint32_t i;
    flags &= mask;
    for (i = 0; i < vk_device->memory_properties.memoryTypeCount; i++)
    {
        if ((vk_device->memory_properties.memoryTypes[i].propertyFlags & mask) == flags) return i;
    }
    return -1;
}

static struct buffer *create_buffer_storage( TEB *teb, GLenum target, GLuint name, size_t size, const void *data, GLbitfield flags )
{
    VkExportMemoryAllocateInfo export_alloc =
    {
        .sType = VK_STRUCTURE_TYPE_EXPORT_MEMORY_ALLOCATE_INFO,
        .handleTypes = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT,
    };
    VkMemoryAllocateInfo alloc_info =
    {
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .pNext = &export_alloc,
        .allocationSize = size,
    };
    VkMemoryGetFdInfoKHR fd_info =
    {
        .sType = VK_STRUCTURE_TYPE_MEMORY_GET_FD_INFO_KHR,
        .handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT,
    };
    const struct opengl_funcs *funcs = teb->glTable;
    GLuint buffer_name = name ? name : get_target_name( teb, target );
    uint32_t type_mask = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
    struct opengl_client_context *client;
    uint32_t desired_type = type_mask;
    struct vk_device *vk_device;
    struct opengl_context *ctx;
    struct buffer *buffer;
    int fd, memory_type;
    VkResult vr;

    if (!(flags & (GL_MAP_READ_BIT | GL_MAP_WRITE_BIT))) return NULL;
    if (!(ctx = get_current_context( teb, NULL, NULL, &client ))) return FALSE;
    if ((!(vk_device = buffers.vk_device) || !vk_device->vk_device) && !ctx->extensions[GL_AMD_pinned_memory]) return NULL;

    if (!(buffer = calloc( 1, sizeof(*buffer) ))) return NULL;
    buffer->name = buffer_name;
    buffer->size = size;
    buffer->vk_device = vk_device;

    if (!vk_device && ctx->extensions[GL_AMD_pinned_memory])
    {
        if (!buffer_vm_alloc( teb, buffer, size )) return NULL;
        if (data) memcpy( buffer->vm_ptr, data, size );
        buffer->pinned = TRUE;

        funcs->p_glBindBuffer( GL_EXTERNAL_VIRTUAL_MEMORY_BUFFER_AMD, buffer_name );
        funcs->p_glBufferData( GL_EXTERNAL_VIRTUAL_MEMORY_BUFFER_AMD, size, buffer->vm_ptr, GL_DYNAMIC_COPY );
        TRACE( "created buffer %p with pinned memory %p\n", buffer, buffer->vm_ptr );
        return buffer;
    }

    if (flags & GL_CLIENT_STORAGE_BIT) desired_type &= ~VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
    memory_type = find_vk_memory_type( vk_device, desired_type, type_mask );
    if (memory_type == -1) /* if we can’t find a matching type, try ignoring GL_CLIENT_STORAGE_BIT */
        memory_type = find_vk_memory_type( vk_device, desired_type, type_mask & ~VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT );
    if (memory_type == -1)
    {
        WARN( "Could not find memory type\n" );
        free_buffer( funcs, buffer );
        return NULL;
    }
    alloc_info.memoryTypeIndex = memory_type;

    vr = vk_device->p_vkAllocateMemory( vk_device->vk_device, &alloc_info, NULL, &buffer->vk_memory );
    if (vr)
    {
        ERR( "vkAllocateMemory failed: %d\n", vr );
        free_buffer( funcs, buffer );
        return NULL;
    }

    if (data)
    {
        VkMemoryMapInfoKHR map_info =
        {
            .sType = VK_STRUCTURE_TYPE_MEMORY_MAP_INFO_KHR,
            .memory = buffer->vk_memory,
            .size = VK_WHOLE_SIZE,
        };
        VkMemoryUnmapInfoKHR unmap_info =
        {
            .sType = VK_STRUCTURE_TYPE_MEMORY_UNMAP_INFO_KHR,
            .memory = buffer->vk_memory,
        };
        void *ptr;

        vr = vk_device->p_vkMapMemory2KHR( vk_device->vk_device, &map_info, &ptr );
        if (vr)
        {
            ERR( "vkMapMemory2KHR failed: %d\n", vr );
            free_buffer( funcs, buffer );
            return NULL;
        }

        memcpy( ptr, data, size );
        vk_device->p_vkUnmapMemory2KHR( vk_device->vk_device, &unmap_info );
    }

    fd_info.memory = buffer->vk_memory;
    vr = vk_device->p_vkGetMemoryFdKHR( vk_device->vk_device, &fd_info, &fd );
    if (vr)
    {
        ERR( "vkGetMemoryFdKHR failed: %d\n", vr );
        free_buffer( funcs, buffer );
        return NULL;
    }

    funcs->p_glCreateMemoryObjectsEXT( 1, &buffer->gl_memory );
    funcs->p_glImportMemoryFdEXT( buffer->gl_memory, size, GL_HANDLE_TYPE_OPAQUE_FD_EXT, fd );
    if (name)
        funcs->p_glNamedBufferStorageMemEXT( buffer->name, size, buffer->gl_memory, 0 );
    else
        funcs->p_glBufferStorageMemEXT( target, size, buffer->gl_memory, 0 );
    TRACE( "created buffer_storage %p\n", buffer );
    return buffer;
}

static GLint get_buffer_param( TEB *teb, GLenum target, GLenum param )
{
    const struct opengl_funcs *funcs = teb->glTable;
    GLint size = 0;
    if (funcs->p_glGetBufferParameteriv) funcs->p_glGetBufferParameteriv( target, param, &size );
    return size;
}

static GLint get_named_buffer_param( TEB *teb, GLint buffer, GLenum param )
{
    const struct opengl_funcs *funcs = teb->glTable;
    GLint size = 0;
    if (funcs->p_glGetNamedBufferParameteriv) funcs->p_glGetNamedBufferParameteriv( buffer, param, &size );
    return size;
}

static BOOL use_client_pointer( TEB *teb )
{
    struct opengl_context *ctx;
    if (!(ctx = get_current_context( teb, NULL, NULL, NULL ))) return FALSE;
    return ctx->extensions[GL_MESA_map_buffer_client_pointer];
}

static void *map_buffer_client_pointer( TEB *teb, GLenum target, GLuint name, GLintptr offset,
                                        size_t length, GLbitfield access )
{
    const struct opengl_funcs *funcs = teb->glTable;
    SIZE_T alloc_size;
    GLsizeiptr size;
    GLenum err;
    void *ptr;

    /* save the error in the wrapper so we can check for success */
    set_gl_error( teb, funcs->p_glGetError() );

    /* first approach, either this succeeds or the driver needs more client memory */
    if (name) ptr = funcs->p_glMapNamedBufferRange( name, offset, length, access | GL_MAP_CLIENT_POINTER_BIT_MESA );
    else ptr = funcs->p_glMapBufferRange( target, offset, length, access | GL_MAP_CLIENT_POINTER_BIT_MESA );

    /* if the driver needs more client memory GL_OUT_OF_MEMORY is returned and
       GL_BUFFER_CLIENT_POINTER_SIZE_MESA is set to the needed size */
    if ((err = funcs->p_glGetError()) != GL_OUT_OF_MEMORY)
    {
        set_gl_error( teb, err );
        return ptr;
    }

    size = name ? get_named_buffer_param( teb, name, GL_BUFFER_CLIENT_POINTER_SIZE_MESA )
                : get_buffer_param( teb, target, GL_BUFFER_CLIENT_POINTER_SIZE_MESA );
    if (!size)
    {
        set_gl_error( teb, GL_OUT_OF_MEMORY );
        return NULL;
    }

    alloc_size = size;
    if (NtAllocateVirtualMemory( GetCurrentProcess(), &ptr, zero_bits, &alloc_size,
                                 MEM_COMMIT, PAGE_READWRITE ))
    {
        WARN( "NtAllocateVirtualMemory failed, freeing client pointer ranges and trying again\n" );
        free_client_pointer_ranges( teb, 0 );

        if (NtAllocateVirtualMemory( GetCurrentProcess(), &ptr, zero_bits, &alloc_size,
                                     MEM_COMMIT, PAGE_READWRITE ))
        {
            WARN( "NtAllocateVirtualMemory failed, freeing all client pointer ranges and trying again\n" );
            free_client_pointer_ranges( teb, GL_CLIENT_POINTER_RELEASE_ALL_MESA );

            if (NtAllocateVirtualMemory( GetCurrentProcess(), &ptr, zero_bits, &alloc_size,
                                         MEM_COMMIT, PAGE_READWRITE ))
            {
                ERR( "NtAllocateVirtualMemory failed\n" );
                set_gl_error( teb, GL_OUT_OF_MEMORY );
                return NULL;
            }
        }
    }

    TRACE( "Allocated Wow64 client pointer range at %p - %p.\n", ptr, (uint8_t *)ptr + size );
    assert( size == alloc_size );
    funcs->p_glAddClientPointerRangeMESA( ptr, alloc_size );

    /* second approach with new memory */
    if (name) ptr = funcs->p_glMapNamedBufferRange( name, offset, length, access | GL_MAP_CLIENT_POINTER_BIT_MESA );
    else ptr = funcs->p_glMapBufferRange( target, offset, length, access | GL_MAP_CLIENT_POINTER_BIT_MESA );

    /* the mapping could have failed or gotten client memory from another thread */
    free_client_pointer_ranges( teb, 0 );
    return ptr;
}

static void *wow64_map_buffer( TEB *teb, struct buffer *buffer, GLenum target, GLuint name, GLintptr offset,
                               size_t length, GLbitfield access, void *ptr )
{
    const struct opengl_funcs *funcs = teb->glTable;

    if (buffer && buffer->map_ptr)
    {
        set_gl_error( teb, GL_INVALID_OPERATION );
        return NULL;
    }

    if (buffer && buffer->vk_memory)
    {
        VkMemoryMapPlacedInfoEXT placed_info =
        {
            .sType = VK_STRUCTURE_TYPE_MEMORY_MAP_PLACED_INFO_EXT,
        };
        VkMemoryMapInfoKHR map_info =
        {
            .sType = VK_STRUCTURE_TYPE_MEMORY_MAP_INFO_KHR,
            .flags = VK_MEMORY_MAP_PLACED_BIT_EXT,
            .pNext = &placed_info,
            .memory = buffer->vk_memory,
            .size = VK_WHOLE_SIZE,
        };
        VkResult vr;
        struct vk_device *vk_device = buffers.vk_device;

        if (!buffer_vm_alloc( teb, buffer, buffer->size )) return NULL;
        placed_info.pPlacedAddress = buffer->vm_ptr;
        vr = vk_device->p_vkMapMemory2KHR( vk_device->vk_device, &map_info, &buffer->host_ptr );
        if (vr)
        {
            ERR( "vkMapMemory2KHR failed: %d\n", vr );
            return NULL;
        }
        assert( buffer->host_ptr == buffer->vm_ptr );
        buffer->map_ptr = (char *)buffer->vm_ptr + offset;
        TRACE( "returning vk mapping %p\n", buffer->map_ptr );
        return buffer->map_ptr;
    }

    if (buffer && buffer->pinned)
    {
        buffer->map_ptr = (char *)buffer->vm_ptr + offset;
        TRACE( "returning pinned ptr %p\n", buffer->map_ptr );
        return buffer->map_ptr;
    }

    if (!ptr) return NULL;

    if (!buffer)
    {
        struct buffer *previous;
        GLint size;

        if (name) funcs->p_glGetNamedBufferParameteriv( name, GL_BUFFER_SIZE, &size );
        else funcs->p_glGetBufferParameteriv( target, GL_BUFFER_SIZE, &size );

        if (!(buffer = calloc( 1, sizeof(*buffer) ))) return NULL;
        buffer->name = name ? name : get_target_name( teb, target );
        buffer->size = size;
        previous = set_named_buffer_storage( teb, buffer->name, buffer );
        assert( !previous );
        TRACE( "allocated buffer %p for %u\n", buffer, buffer->name );
    }

    buffer->host_ptr = ptr;
    if (!offset && !length) length = buffer->size;
    if (ULongToPtr(PtrToUlong(ptr)) == ptr) /* we're lucky */
    {
        buffer->map_ptr = ptr;
        TRACE( "returning %p\n", buffer->map_ptr );
        return buffer->map_ptr;
    }

    if (access & GL_MAP_PERSISTENT_BIT)
    {
        FIXME( "GL_MAP_PERSISTENT_BIT not supported!\n" );
        goto unmap;
    }

    if (!buffer_vm_alloc( teb, buffer, length + (offset & 0xf) )) goto unmap;
    buffer->map_ptr = (char *)buffer->vm_ptr + (offset & 0xf);
    buffer->copy_length = (access & GL_MAP_WRITE_BIT) ? length : 0;
    if (!(access & (GL_MAP_INVALIDATE_RANGE_BIT | GL_MAP_INVALIDATE_BUFFER_BIT)))
    {
        static int once;
        if (!once++)
            FIXME( "Doing a copy of a mapped buffer (expect performance issues)\n" );

        TRACE( "Copying %#zx from buffer at %p to wow64 buffer %p\n", length, buffer->host_ptr,
               buffer->map_ptr );
        memcpy( buffer->map_ptr, buffer->host_ptr, length );
    }
    TRACE( "returning copy buffer %p\n", buffer->map_ptr );
    return buffer->map_ptr;

unmap:
    if (name) funcs->p_glUnmapNamedBuffer( name );
    else funcs->p_glUnmapBuffer( target );
    return 0;
}

static GLbitfield map_range_flags_from_map_flags( GLenum flags )
{
    switch (flags)
    {
        case GL_READ_ONLY: return GL_MAP_READ_BIT;
        case GL_WRITE_ONLY: return GL_MAP_WRITE_BIT;
        case GL_READ_WRITE: return GL_MAP_READ_BIT | GL_MAP_WRITE_BIT;
        default:
            ERR( "invalid map flags %#x\n", flags );
            return GL_MAP_READ_BIT | GL_MAP_WRITE_BIT;
    }
}

void wow64_glDeleteBuffers( TEB *teb, GLsizei n, const GLuint *names, PFN_glDeleteBuffers p_glDeleteBuffers )
{
    const struct opengl_funcs *funcs = teb->glTable;
    struct buffer **tmp;
    GLsizei i;

    if ((tmp = malloc( n * sizeof(*tmp) )))
    {
        pthread_mutex_lock( &wgl_lock );
        for (i = 0; i < n; i++) tmp[i] = names[i] ? set_buffer_storage( names[i], NULL ) : NULL;
        pthread_mutex_unlock( &wgl_lock );

        for (i = 0; i < n; i++) if (tmp[i]) free_buffer( funcs, tmp[i] );
        free( tmp );
    }

    p_glDeleteBuffers( n, names );
}

void wow64_glBufferStorage( TEB *teb, GLenum target, GLsizeiptr size, const void *data,
                            GLbitfield flags, PFN_glBufferStorage p_glBufferStorage )
{
    const struct opengl_funcs *funcs = teb->glTable;
    struct buffer *buffer = NULL, *previous;

    if (use_client_pointer( teb )) return p_glBufferStorage( target, size, data, flags | GL_MAP_CLIENT_POINTER_BIT_MESA );

    if (flags & GL_MAP_PERSISTENT_BIT) buffer = create_buffer_storage( teb, target, 0, size, data, flags );
    previous = set_target_buffer_storage( teb, target, buffer );
    if (!buffer) p_glBufferStorage( target, size, data, flags );
    if (previous) free_buffer( funcs, previous );
}

void wow64_glNamedBufferStorage( TEB *teb, GLuint name, GLsizeiptr size, const void *data,
                                 GLbitfield flags, PFN_glNamedBufferStorage p_glNamedBufferStorage )
{
    const struct opengl_funcs *funcs = teb->glTable;
    struct buffer *buffer = NULL, *previous;

    if (use_client_pointer( teb )) return p_glNamedBufferStorage( name, size, data, flags | GL_MAP_CLIENT_POINTER_BIT_MESA );

    if (flags & GL_MAP_PERSISTENT_BIT) buffer = create_buffer_storage( teb, 0, name, size, data, flags );
    previous = set_named_buffer_storage( teb, name, buffer );
    if (!buffer) p_glNamedBufferStorage( name, size, data, flags );
    if (previous) free_buffer( funcs, previous );
}

static BOOL wow64_gl_get_buffer_pointer_v( TEB *teb, GLenum target, GLuint name, GLenum pname, PTR32 *wow_ptr )
{
    struct buffer *buffer;
    BOOL ret = FALSE;

    if (pname != GL_BUFFER_MAP_POINTER) return FALSE;
    if ((buffer = name ? get_named_buffer_storage( teb, name ) : get_target_buffer_storage( teb, target )))
    {
        *wow_ptr = PtrToUlong( buffer->map_ptr );
        ret = TRUE;
    }
    return ret;
}

void wow64_glGetBufferPointerv( TEB *teb, GLenum target, GLenum pname, PTR32 *params, PFN_glGetBufferPointerv p_glGetBufferPointerv )
{
    void *ptr;
    if (wow64_gl_get_buffer_pointer_v( teb, target, 0, pname, params )) return;
    p_glGetBufferPointerv( target, pname, &ptr );
    *params = PtrToUlong(ptr);
}

void wow64_glGetNamedBufferPointerv( TEB *teb, GLuint buffer, GLenum pname, PTR32 *params,
                                     PFN_glGetNamedBufferPointerv p_glGetNamedBufferPointerv )
{
    void *ptr;
    if (buffer && wow64_gl_get_buffer_pointer_v( teb, 0, buffer, pname, params )) return;
    p_glGetNamedBufferPointerv( buffer, pname, &ptr );
    *params = PtrToUlong(ptr);
}

void *wow64_glMapBuffer( TEB *teb, GLenum target, GLenum access, PFN_glMapBuffer p_glMapBuffer )
{
    GLbitfield range_access = map_range_flags_from_map_flags( access );
    struct buffer *buffer;
    void *ptr = NULL;

    if (use_client_pointer( teb )) return map_buffer_client_pointer( teb, target, 0, 0, get_buffer_param( teb, target, GL_BUFFER_SIZE ), range_access );

    buffer = get_target_buffer_storage( teb, target );
    if (use_driver_buffer_map( buffer )) ptr = p_glMapBuffer( target, access );
    ptr = wow64_map_buffer( teb, buffer, target, 0, 0, 0, range_access, ptr );
    return ptr;
}

void *wow64_glMapBufferRange( TEB *teb, GLenum target, GLintptr offset, GLsizeiptr length,
                              GLbitfield access, PFN_glMapBufferRange p_glMapBufferRange )
{
    struct buffer *buffer;
    void *ptr = NULL;

    if (use_client_pointer( teb )) return map_buffer_client_pointer( teb, target, 0, offset, length, access );

    buffer = get_target_buffer_storage( teb, target );
    if (use_driver_buffer_map( buffer )) ptr = p_glMapBufferRange( target, offset, length, access );
    ptr = wow64_map_buffer( teb, buffer, target, 0, offset, length, access, ptr );
    return ptr;
}

void *wow64_glMapNamedBuffer( TEB *teb, GLuint name, GLenum access, PFN_glMapNamedBuffer p_glMapNamedBuffer )
{
    GLbitfield range_access = map_range_flags_from_map_flags( access );
    struct buffer *buffer;
    void *ptr = NULL;

    if (use_client_pointer( teb )) return map_buffer_client_pointer( teb, 0, name, 0, get_named_buffer_param( teb, name, GL_BUFFER_SIZE ), range_access );

    buffer = get_named_buffer_storage( teb, name );
    if (use_driver_buffer_map( buffer )) ptr = p_glMapNamedBuffer( name, access );
    ptr = wow64_map_buffer( teb, buffer, 0, name, 0, 0, range_access, ptr );
    return ptr;
}

void *wow64_glMapNamedBufferRange( TEB *teb, GLuint name, GLintptr offset, GLsizeiptr length,
                                   GLbitfield access, PFN_glMapNamedBufferRange p_glMapNamedBufferRange )
{
    struct buffer *buffer;
    void *ptr = NULL;

    if (use_client_pointer( teb )) return map_buffer_client_pointer( teb, 0, name, offset, length, access );

    buffer = get_named_buffer_storage( teb, name );
    if (use_driver_buffer_map( buffer )) ptr = p_glMapNamedBufferRange( name, offset, length, access );
    ptr = wow64_map_buffer( teb, buffer, 0, name, offset, length, access, ptr );
    return ptr;
}

static BOOL wow64_unmap_buffer( TEB *teb, struct buffer *buffer )
{
    if (buffer->vk_memory)
    {
        if (!buffer->map_ptr)
        {
            set_gl_error( teb, GL_INVALID_OPERATION );
            return FALSE;
        }
        unmap_vk_buffer( buffer );
    }

    if (buffer->copy_length)
    {
        TRACE( "Copying %#zx from wow64 buffer %p to buffer %p\n", buffer->copy_length,
               buffer->map_ptr, buffer->host_ptr );
        memcpy( buffer->host_ptr, buffer->map_ptr, buffer->copy_length );
        buffer->copy_length = 0;
    }

    buffer->host_ptr = buffer->map_ptr = NULL;
    return TRUE;
}

GLboolean wow64_glUnmapBuffer( TEB *teb, GLenum target, PFN_glUnmapBuffer p_glUnmapBuffer )
{
    struct buffer *buffer;
    GLboolean ret;

    if ((buffer = get_target_buffer_storage( teb, target ))) ret = wow64_unmap_buffer( teb, buffer );
    if (use_driver_buffer_map( buffer )) ret = p_glUnmapBuffer( target );
    if (use_client_pointer( teb )) free_client_pointer_ranges( teb, 0 );
    return ret;
}

GLboolean wow64_glUnmapNamedBuffer( TEB *teb, GLuint name, PFN_glUnmapBuffer p_glUnmapNamedBuffer )
{
    struct buffer *buffer;
    GLboolean ret;

    if ((buffer = get_named_buffer_storage( teb, name ))) ret = wow64_unmap_buffer( teb, buffer );
    if (use_driver_buffer_map( buffer )) ret = p_glUnmapNamedBuffer( name );
    if (use_client_pointer( teb )) free_client_pointer_ranges( teb, 0 );
    return ret;
}

void wow64_glFlushMappedBufferRange( TEB *teb, GLenum target, GLintptr offset, GLsizeiptr length,
                                     PFN_glFlushMappedBufferRange p_glFlushMappedBufferRange )
{
    struct buffer *buffer;

    if ((buffer = get_target_buffer_storage( teb, target ))) flush_buffer( teb, buffer, offset, length );
    if (use_driver_buffer_map( buffer )) p_glFlushMappedBufferRange( target, offset, length );
}

void wow64_glFlushMappedNamedBufferRange( TEB *teb, GLuint name, GLintptr offset, GLsizeiptr length,
                                          PFN_glFlushMappedNamedBufferRange p_glFlushMappedNamedBufferRange )
{
    struct buffer *buffer;

    if ((buffer = get_named_buffer_storage( teb, name ))) flush_buffer( teb, buffer, offset, length );
    if (use_driver_buffer_map( buffer )) p_glFlushMappedNamedBufferRange( name, offset, length );
}

void wow64_glBufferAttachMemoryNV( TEB *teb, GLenum target, GLuint memory, GLuint64 offset, PFN_glBufferAttachMemoryNV p_glBufferAttachMemoryNV )
{
    const struct opengl_funcs *funcs = teb->glTable;
    struct buffer *buffer;

    if ((buffer = set_target_buffer_storage( teb, target, NULL ))) free_buffer( funcs, buffer );
    p_glBufferAttachMemoryNV( target, memory, offset );
}

static GLenum map_usage_client_pointer( GLenum usage )
{
    assert( usage >= GL_STREAM_DRAW && usage <= GL_DYNAMIC_COPY );
    return usage + GL_CLIENT_POINTER_STREAM_DRAW_MESA - GL_STREAM_DRAW;
}

void wow64_glBufferData( TEB *teb, GLenum target, GLsizeiptr size, const void *data, GLenum usage, PFN_glBufferData p_glBufferData )
{
    const struct opengl_funcs *funcs = teb->glTable;
    struct buffer *buffer;

    if (use_client_pointer( teb )) return p_glBufferData( target, size, data, map_usage_client_pointer( usage ) );

    if ((buffer = set_target_buffer_storage( teb, target, NULL ))) free_buffer( funcs, buffer );
    p_glBufferData( target, size, data, usage );
}

void wow64_glBufferStorageMemEXT( TEB *teb, GLenum target, GLsizeiptr size, GLuint memory, GLuint64 offset, PFN_glBufferStorageMemEXT p_glBufferStorageMemEXT )
{
    const struct opengl_funcs *funcs = teb->glTable;
    struct buffer *buffer;

    if ((buffer = set_target_buffer_storage( teb, target, NULL ))) free_buffer( funcs, buffer );
    p_glBufferStorageMemEXT( target, size, memory, offset );
}

void wow64_glNamedBufferAttachMemoryNV( TEB *teb, GLuint name, GLuint memory, GLuint64 offset, PFN_glNamedBufferAttachMemoryNV p_glNamedBufferAttachMemoryNV )
{
    const struct opengl_funcs *funcs = teb->glTable;
    struct buffer *buffer;

    if ((buffer = set_named_buffer_storage( teb, name, NULL ))) free_buffer( funcs, buffer );
    p_glNamedBufferAttachMemoryNV( name, memory, offset );
}

void wow64_glNamedBufferData( TEB *teb, GLuint name, GLsizeiptr size, const void *data, GLenum usage, PFN_glNamedBufferData p_glNamedBufferData )
{
    const struct opengl_funcs *funcs = teb->glTable;
    struct buffer *buffer;

    if (use_client_pointer( teb )) return p_glNamedBufferData( name, size, data, map_usage_client_pointer( usage ) );

    if ((buffer = set_named_buffer_storage( teb, name, NULL ))) free_buffer( funcs, buffer );
    p_glNamedBufferData( name, size, data, usage );
}

void wow64_glNamedBufferStorageMemEXT( TEB *teb, GLuint name, GLsizeiptr size, GLuint memory, GLuint64 offset, PFN_glNamedBufferStorageMemEXT p_glNamedBufferStorageMemEXT )
{
    const struct opengl_funcs *funcs = teb->glTable;
    struct buffer *buffer;

    if ((buffer = set_named_buffer_storage( teb, name, NULL ))) free_buffer( funcs, buffer );
    p_glNamedBufferStorageMemEXT( name, size, memory, offset );
}

NTSTATUS wow64_thread_attach( void *args )
{
    return thread_attach( get_teb64( (ULONG_PTR)args ));
}

NTSTATUS wow64_process_detach( void *args )
{
    NTSTATUS status;

    if ((status = process_detach( NULL ))) return status;

    return STATUS_SUCCESS;
}

NTSTATUS wow64_thread_detach( void *args )
{
    TEB *teb = args;
    if (use_client_pointer( teb )) free_client_pointer_ranges( teb, GL_CLIENT_POINTER_RELEASE_ALL_MESA );
    return thread_detach( args );
}

NTSTATUS wow64_set_root_context( void *args )
{
    struct
    {
        PTR32 teb;
        UINT64 root_context;
    } *params32 = args;
    struct set_root_context_params params =
    {
        .teb = get_teb64(params32->teb),
        .root_context = params32->root_context,
    };
    return set_root_context( &params );
}

NTSTATUS wow64_get_pixel_formats( void *args )
{
    struct
    {
        PTR32 teb;
        PTR32 hdc;
        PTR32 formats;
        UINT max_formats;
        UINT num_formats;
        UINT num_onscreen_formats;
    } *params32 = args;
    struct get_pixel_formats_params params =
    {
        .teb = get_teb64(params32->teb),
        .hdc = ULongToPtr(params32->hdc),
        .formats = ULongToPtr(params32->formats),
        .max_formats = params32->max_formats,
    };
    NTSTATUS status;
    status = get_pixel_formats( &params );
    params32->num_formats = params.num_formats;
    params32->num_onscreen_formats = params.num_onscreen_formats;
    return status;
}

#endif
