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

// TRIANGLE_NORMAL

float get_quality() {//quality based on the normal
	vec3 A = (gs_in[0].pos_in).xyz;
	vec3 B = (gs_in[1].pos_in).xyz;
	vec3 C = (gs_in[2].pos_in).xyz;

	if (A.x < 0.0||C.x < 0.0||B.x < 0.0)
		return 0;

	vec3 AB = B-A;
	vec3 AC = C-A;

	float normal_camera_x = AB.y*AC.z-AC.y*AB.z;
	float normal_camera_y = AB.z*AC.x-AC.z*AB.x;
	float normal_camera_z = AB.x*AC.y-AC.x*AB.y;
	vec3 n = vec3(normal_camera_x, normal_camera_y, normal_camera_z);
	vec3 center = (A+B+C)/3.0;
	//float v = dot(normalize(n),normalize(center));
	float v = dot(normalize(n),center);

	return 15.0*(max(0.0,abs(v)-0.3)/(1.0-0.3));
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