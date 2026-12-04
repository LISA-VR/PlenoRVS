#version 420 core
// Step 1
layout(location=3) out vec4 color;
layout(location=4) out float quality;
// End Step 1

uniform sampler2D accumulator_image;
uniform sampler2D new_image;

uniform sampler2D accumulator_quality;

uniform sampler2D new_triangle_quality;

uniform sampler2D new_depth;

uniform float blending_factor;
uniform float input_distance;

in vec2 vs_position;

void main(void)
{
	float accu_quality = texture(accumulator_quality, vs_position).x;

	float n_triangle_quality = texture(new_triangle_quality, vs_position).x;
	float n_depth = texture(new_depth, vs_position).x;

	vec4 accu_color = texture(accumulator_image, vs_position);
	vec4 n_color = texture(new_image, vs_position);
	if(n_color.a > 0.f)
	{
		n_color = n_color/n_color.a;
	}

	float accu_w;
	float new_w;
	if(blending_factor > 0.5f)
	{
		accu_w = pow(accu_quality, blending_factor);
		new_w = pow(n_triangle_quality/n_depth/input_distance, blending_factor);
	}
	else if (blending_factor < 0.f)
	{
		accu_w = accu_quality;
		new_w = 0.001*n_triangle_quality/n_depth/input_distance;
		//new_w = max(0.001*n_triangle_quality/n_depth/input_distance,1.f);
	}
	else{
		accu_w = 1.0;
		new_w = 1.0;
	}
	if (n_depth == 0.0f || n_triangle_quality == 0.0f)
		new_w=0.0f;
	if (accu_quality == 0.0f)
		accu_w=0.0f;

	vec4 tmp_color = accu_w*accu_color + new_w*n_color;
	if (accu_w + new_w >0.0f)
		tmp_color /= (accu_w + new_w);
	if (blending_factor < 0.f)
	{
		if (accu_w > new_w || new_w == 0.f)
			tmp_color=accu_color;
		else
			tmp_color=n_color;
	}
	color = tmp_color;

	float tmp_quality = accu_w + new_w;
	if (tmp_quality > 0.0f)
	{
		if(blending_factor > 0.5f)
			{
				quality = pow(tmp_quality, 1.0f/blending_factor);
			}
			else if (blending_factor < 0.f){
				quality = max(accu_w, new_w);
			}
			else{
				quality = tmp_quality;
			}
	}
	else
	{
		quality = 0.0f;
		//color = n_color; //inpainting
	}
}