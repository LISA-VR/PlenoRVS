#version 420 core

layout(location = 0) in float empty_value;
uniform sampler2D depth_texture;
uniform sampler2D mask_texture;
uniform sampler2D polynomial1_texture;
uniform sampler2D polynomial2_texture;
uniform sampler2D polynomial3_texture;
uniform sampler2D polynomial4_texture;
uniform sampler2D polynomial5_texture;
uniform sampler2D nl_output_mask;

out VS_OUT {
	vec2 uv;
	float depth;
	vec3 pos_in; //for normal computation
	vec3 pos_out; //for normal computation
	float alpha;
} vs_out;

uniform float w;
uniform float h;
uniform float n_w;
uniform float n_h;
uniform float sensor;


// Rotation and translation
uniform mat3 R;
uniform vec3 t;

// Input/output projection types 0 perspective, 1 erp, 2 plenoptic, 3 Xslit, 4 orthographic
uniform int projection_in;
uniform int projection_out;

// Perspective unprojection
uniform vec2 f;
uniform vec2 p;

// Perspective projection
uniform vec2 n_f;
uniform vec2 n_p;


uniform float max_depth;

vec2 get_position_from_Vertex_ID(int id, float width) {
	int y = id / int(width);
	int x = id - y * int(width);
	return vec2(float(x), float(y));
}

vec2 get_pos_in_plane(){
	vec3 transl = -transpose(R)*t;
	vec2 uv = get_position_from_Vertex_ID(gl_VertexID, w);
	vec4 d = texture(depth_texture, vec2(uv.x/w, uv.y/h)).xyzw;
	mat2 m = mat2(d.x,0,0,d.x);//column major
	mat2 A = -transl.x/f.x*m+(1.f)*mat2(1.f,0.f,0.f,1.f);
	mat2 Ainv = inverse(A);
	return Ainv*(transl.yz+(transl.x/f.x)*(uv-p));
}

vec2 polynomial(vec2 st, vec4 p1, vec4 p2, vec4 p3, vec4 p4, vec4 p5){
	float u =    st.x*st.x*st.x*p1.x
                +st.x*st.x*st.y*p1.y
                +st.x*st.y*st.y*p1.z
                +st.y*st.y*st.y*p1.w
                +st.x*st.x*p2.x
                +st.x*st.y*p2.y
                +st.y*st.y*p2.z
                +st.x*p2.w
                +st.y*p3.x;
	float v =    st.x*st.x*st.x*p3.z
                +st.x*st.x*st.y*p3.w
                +st.x*st.y*st.y*p4.x
                +st.y*st.y*st.y*p4.y
                +st.x*st.x*p4.z
                +st.x*st.y*p4.w
                +st.y*st.y*p5.x
                +st.x*p5.y
                +st.y*p5.z;
    return vec2(u,v);
}

vec2 interpolate_polynomial(vec2 xy,vec2 st){
	//vec3 transl = -transpose(R)*t;
	vec4 p1 = texture(polynomial1_texture, vec2(xy.x/w, xy.y/h)).xyzw;
	vec4 p2 = texture(polynomial2_texture, vec2(xy.x/w, xy.y/h)).xyzw;
	vec4 p3 = texture(polynomial3_texture, vec2(xy.x/w, xy.y/h)).xyzw;
	vec4 p4 = texture(polynomial4_texture, vec2(xy.x/w, xy.y/h)).xyzw;
	vec4 p5 = texture(polynomial5_texture, vec2(xy.x/w, xy.y/h)).xyzw;
	// vec2 st = transl.yz;
	return xy.xy+polynomial(st,p1,p2,p3,p4,p5) -p;
}

vec2 apply_matrix(vec2 t2){
	vec2 xy = get_position_from_Vertex_ID(gl_VertexID, w);
	float d = texture(depth_texture, vec2(xy.x/w, xy.y/h)).x;
	float mask = texture(mask_texture, vec2(xy.x/w, xy.y/h)).x;

	mat2 m = mat2(f.x*d/f.x,0,0.0,f.x*d/f.x);//column major
	vec2 uv = (m*t2)+xy/*+n_p*/-p;
	vs_out.uv = vec2(xy.x / w, xy.y / h);
	float depth =min(abs(1.f/m[0][0]),1.0);//0.5;

	vec3 transl = -transpose(R)*t;
	vec2 st = transl.yz;
	if (false &&(mask < 0.1 ||
            texture(mask_texture, vec2(xy.x/w, (xy.y-1)/h)).x < 0.1 ||
            texture(mask_texture, vec2((xy.x-1)/w, xy.y/h)).x < 0.1 ||
            texture(mask_texture, vec2((xy.x+1)/w, xy.y/h)).x < 0.1 ||
            texture(mask_texture, vec2(xy.x/w, (xy.y+1)/h)).x < 0.1 ||
            texture(mask_texture, vec2((xy.x-1)/w, (xy.y-1)/h)).x < 0.1 ||
            texture(mask_texture, vec2((xy.x-1)/w, (xy.y+1)/h)).x < 0.1 ||
            texture(mask_texture, vec2((xy.x+1)/w, (xy.y-1)/h)).x < 0.1 ||
            texture(mask_texture, vec2((xy.x+1)/w, (xy.y+1)/h)).x < 0.1
        ))
        {
        //return vec2(uv.x, uv.y);
        vs_out.depth = /*0.5+*/0.5*depth/max_depth;
        return (m*t2)+xy-p;
        }
    else
        {
        vs_out.depth = 0.5*depth/max_depth;
        vec2 new_pos_uv = interpolate_polynomial(xy,t2);
		vec2 new_pos_xy = vec2((new_pos_uv.x+p.x)/w, (new_pos_uv.y+p.y)/h);
		//float output_mask = texture(nl_output_mask, vec2(new_pos_xy.x, new_pos_xy.y)).x;
		//if ( output_mask > 0.1)
			return interpolate_polynomial(xy,t2);
		//else 
			//return vec2(-w,-h);
        }
}

void apply_rotation(vec2 uv){


	vec3 dir = vec3(f.x,-uv.x,-uv.y);
	vec3 n_dir = /*transpose*/(R)*dir;
	float x = n_f.x/n_dir.x;
	n_dir = (x*n_dir)+vec3(0,n_w-n_p.x,n_h-n_p.y);
	gl_Position = vec4(-2.0*n_dir.y/n_w+1.0, 2.0*n_dir.z/n_h-1.0, 1., 1.);
}

void main(void)
{
	vs_out.alpha = 1.f;
	vec2 t2 = get_pos_in_plane();
	vec3 transl = -transpose(R)*t;
	t2=transl.yz;
	vec2 uv =  apply_matrix(t2);
	apply_rotation(uv);
}