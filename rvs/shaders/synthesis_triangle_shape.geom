#version 420 core

layout(triangles) in;
layout(triangle_strip, max_vertices = 3) out;

in VS_OUT {
	vec2 uv;
	float depth;
	vec3 pos_in; //for normal computation
	vec3 pos_out; //for normal computation
	float alpha;
} gs_in[];

out vec2 gs_uv;
out float gs_quality;
out float gs_depth;
out float gs_alpha;

uniform float w;
uniform float h;
uniform float max_depth;
uniform float min_depth;

// Quality type:

// TRIANGLE SHAPE
float get_quality() { //based on triangle shape
	vec2 A = (gl_in[0].gl_Position).xy * vec2(w, h);
	vec2 B = (gl_in[1].gl_Position).xy * vec2(w, h);
	vec2 C = (gl_in[2].gl_Position).xy * vec2(w, h); //Coordinate in [-w,w]x[-h,h]

	float dab = length(A - B);
	float dac = length(A - C);
	float dbc = length(B - C);

	float M = max(dbc, max(dab, dac));
	float m = min(dbc, min(dab, dac));

	float quality = 15.*max(0.0,m/M-0.3)/(1.0-0.3);
	return quality;
}

// END Quality type

void gen_vertex(int index, float quality) {
	gs_quality = quality;
	if (quality > 000){
		gs_uv = gs_in[index].uv;
		gs_depth = gs_in[index].depth;
		gs_alpha = gs_in[index].alpha;
		//gs_depth = max(gs_in[0].depth,max(gs_in[1].depth,gs_in[2].depth));
	}
	else{
		vec2 uv_max = gs_in[0].uv;
		float d_max = gs_in[0].pos_in.x;
		for (int idx = 1; idx < 3; ++idx){
			if (d_max < gs_in[idx].pos_in.x){
				d_max = gs_in[idx].pos_in.x;
				uv_max = gs_in[idx].uv;
			}
		}
		gs_uv = uv_max;
		gs_depth = d_max;
	}
	gl_Position = gl_in[index].gl_Position;
	EmitVertex();
}

void main() {
	float quality = get_quality();//mix(get_quality_depthdiff(),get_quality_15px(),0.5);
	for(int idx = 0; idx<3; idx++) // pixel inside the picture
		if(gl_in[idx].gl_Position.x < -1 || gl_in[idx].gl_Position.x > 1 || gl_in[idx].gl_Position.y < -1 || gl_in[idx].gl_Position.y > 1)
			return;
	for(int idx = 0; idx<3; idx++) // pixel before the image plane
		if(gl_in[idx].gl_Position.z < 0 || gs_in[idx].depth < 0 || (gs_in[0].pos_out).x < 0 )
			return;
	if (quality>0){
	gen_vertex(0, quality);
	gen_vertex(1, quality);
	gen_vertex(2, quality);
	EndPrimitive();}
}