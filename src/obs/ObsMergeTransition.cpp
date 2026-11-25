#include "ObsMergeTransition.h"

#include "Logging.h"

#include <obs-module.h>

namespace fourclip::ObsMergeTransition {

namespace {

// Pesos da dissolução aditiva: a nova imagem sobe até inteira na metade e a antiga só desce
// depois dela. As texturas são lidas em linear (sRGB), como no fade da libobs.
const char *const MergeEffect = R"(
uniform float4x4 ViewProj;
uniform texture2d tex_a;
uniform texture2d tex_b;
uniform float progress;

sampler_state textureSampler {
	Filter   = Linear;
	AddressU = Clamp;
	AddressV = Clamp;
};

struct VertData {
	float4 pos : POSITION;
	float2 uv  : TEXCOORD0;
};

VertData VSDefault(VertData v_in)
{
	VertData vert_out;
	vert_out.pos = mul(float4(v_in.pos.xyz, 1.0), ViewProj);
	vert_out.uv  = v_in.uv;
	return vert_out;
}

float4 PSMerge(VertData v_in) : TARGET
{
	float4 a = tex_a.Sample(textureSampler, v_in.uv);
	float4 b = tex_b.Sample(textureSampler, v_in.uv);
	float weight_a = saturate(2.0 * (1.0 - progress));
	float weight_b = saturate(2.0 * progress);
	return saturate(a * weight_a + b * weight_b);
}

technique Merge
{
	pass
	{
		vertex_shader = VSDefault(v_in);
		pixel_shader  = PSMerge(v_in);
	}
}
)";

struct Merge
{
    obs_source_t *source = nullptr;
    gs_effect_t *effect = nullptr;
    gs_eparam_t *textureA = nullptr;
    gs_eparam_t *textureB = nullptr;
    gs_eparam_t *progress = nullptr;
};

const char *name(void *)
{
    return "Merge";
}

void *create(obs_data_t *, obs_source_t *source)
{
    char *errors = nullptr;
    obs_enter_graphics();
    gs_effect_t *effect = gs_effect_create(MergeEffect, "fourclip_merge_transition.effect", &errors);
    obs_leave_graphics();
    if (!effect) {
        qCWarning(lcEngine) << "Merge: o efeito não compilou:" << (errors ? errors : "");
        bfree(errors);
        return nullptr; // a libobs marca a fonte como inválida e o 4clip usa o fade no lugar
    }
    bfree(errors);
    auto *merge = new Merge{source, effect, gs_effect_get_param_by_name(effect, "tex_a"),
                            gs_effect_get_param_by_name(effect, "tex_b"),
                            gs_effect_get_param_by_name(effect, "progress")};
    return merge;
}

void destroy(void *data)
{
    auto *merge = static_cast<Merge *>(data);
    obs_enter_graphics();
    gs_effect_destroy(merge->effect);
    obs_leave_graphics();
    delete merge;
}

void drawPair(void *data, gs_texture_t *a, gs_texture_t *b, float t, uint32_t cx, uint32_t cy)
{
    auto *merge = static_cast<Merge *>(data);
    const bool previous = gs_framebuffer_srgb_enabled();
    gs_enable_framebuffer_srgb(true);
    gs_effect_set_texture_srgb(merge->textureA, a);
    gs_effect_set_texture_srgb(merge->textureB, b);
    gs_effect_set_float(merge->progress, t);
    while (gs_effect_loop(merge->effect, "Merge"))
        gs_draw_sprite(nullptr, 0, cx, cy);
    gs_enable_framebuffer_srgb(previous);
}

void render(void *data, gs_effect_t *)
{
    obs_transition_video_render(static_cast<Merge *>(data)->source, drawPair);
}

// O som cruza como no fade: a dissolução aditiva é só da imagem.
float mixA(void *, float t)
{
    return 1.0f - t;
}

float mixB(void *, float t)
{
    return t;
}

bool renderAudio(void *data, uint64_t *timestamp, obs_source_audio_mix *audio, uint32_t mixers, size_t channels,
                 size_t sampleRate)
{
    return obs_transition_audio_render(static_cast<Merge *>(data)->source, timestamp, audio, mixers, channels,
                                       sampleRate, mixA, mixB);
}

gs_color_space colorSpace(void *data, size_t, const gs_color_space *)
{
    return obs_transition_video_get_color_space(static_cast<Merge *>(data)->source);
}

} // namespace

void registerType()
{
    if (obs_source_get_display_name(Id))
        return;
    obs_source_info info = {};
    info.id = Id;
    info.type = OBS_SOURCE_TYPE_TRANSITION;
    info.get_name = name;
    info.create = create;
    info.destroy = destroy;
    info.video_render = render;
    info.audio_render = renderAudio;
    info.video_get_color_space = colorSpace;
    obs_register_source(&info);
}

} // namespace fourclip::ObsMergeTransition
