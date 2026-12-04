#version 420 core

uniform sampler2D image_texture;
uniform sampler2D depth_texture;

in vec2 gs_uv;
in float gs_quality;
in float gs_depth;
in float gs_alpha;

layout(location=0) out vec4 color;
layout(location=1) out float depth;
layout(location=2) out float quality;

uniform float max_depth;

void main(void)
{
	color = texture(image_texture, gs_uv).rgba;
	color = color*gs_alpha;

	//depth = gs_depth/max_depth/1000.0;//*100.0;
	//quality = 0.01*gs_quality/depth/depth/depth; //version lambertien
	depth = gs_depth/max_depth;
	quality = gs_quality/15.0/depth/depth;///depth; //version mix (a verifier sur lambertien)//remettre/depth is not equirectangular
 	//quality = 0.1*gs_quality; //version non-lambertien only

    if(quality >0.0f){
        // gl_FragDepth = int(15.0*gs_depth/max_depth)/15;//TODO this quantization is done to get nice plenoptic images
        gl_FragDepth = gs_depth/max_depth;
        // gl_FragDepth = 1.0/gs_quality;
        depth = 1.0/gs_quality;//1.0/gs_quality if gs_quality already contain depth -- depth/gs_quality if gs_quality doesnt contain deptg
		}
        else
        {
            gl_FragDepth = 1.99;
			depth = 1.0;
			quality = 0.0;//set to 0 to discard
        } //version non-lambertien only
	return;
			
}