#version 420 core

layout(location = 0) in float empty_value;
uniform sampler2D depth_texture;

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

// Equirectangular unprojection
uniform float phi0;
uniform float theta0;
uniform float dphi_du;
uniform float dtheta_dv;

// Equirectangular projection
uniform float u0;
uniform float v0;
uniform float du_dphi;
uniform float dv_dtheta;


// Plenoptic unprojection

uniform float plenoptic_diameter;
uniform vec2  plenoptic_center;
uniform float plenoptic_pixelsize;
uniform float plenoptic_s;
uniform float plenoptic_D;
uniform float plenoptic_F;
uniform int   plenoptic_config;

// Plenoptic projection
uniform float n_plenoptic_diameter;
uniform vec2  n_plenoptic_center;
uniform float n_plenoptic_pixelsize;
uniform float n_plenoptic_s;
uniform float n_plenoptic_D;
uniform float n_plenoptic_F;
uniform int   n_plenoptic_config;
uniform int	  n_plenoptic_shift;
uniform int	  n_plenoptic_line;
		
// Xslit unprojection
//image plane is at f
uniform vec2 slit_angles; //angle of slits
uniform float slit_dist; //distance between slits

// Xslit projection
uniform mat4 P1; //Plucker matrix of slit 1
uniform mat4 P2; //Pluker matrix of slit 2
uniform mat4 M1; //Plucker matrix
uniform mat4 M2; //Plucker matrix
uniform mat4 M3; //Plucker matrix

// Orthographic projection
uniform float orthoRatio;

uniform float max_depth;

vec2 get_position_from_Vertex_ID(int id, float width) {
	int y = id / int(width);
	int x = id - y * int(width);
	return vec2(float(x), float(y));
}

vec3 unproject_equirectangular() {
	// Image coordinates
	vec2 xy = get_position_from_Vertex_ID(gl_VertexID, w);
	float d = texture(depth_texture, vec2(xy.x/w, xy.y/h)).x*max_depth;

	// Spherical coordinates
	float phi = phi0 + xy.x * dphi_du;
	float theta = theta0 + xy.y * dtheta_dv;

	// World coordinates
	return d * vec3(cos(theta) * cos(phi),
					cos(theta) * sin(phi),
					sin(theta));
}

vec3 unproject_perspective() {
	// Image coordinates
	vec2 xy = get_position_from_Vertex_ID(gl_VertexID, w);
	float d = texture(depth_texture, vec2(xy.x/w, xy.y/h)).x*max_depth;

	// World coordinates
	return vec3(
		d,
		-(d / f.x) * (xy.x - p.x),
		-(d / f.y) * (xy.y - p.y));
}

vec3 unproject_plenoptic() {
	// Image coordinates
	vec2 xy = get_position_from_Vertex_ID(gl_VertexID, w);
	float diam = plenoptic_diameter;
	vec2 center = plenoptic_center;
	float pix = plenoptic_pixelsize;
	float s = plenoptic_s;
	float D = plenoptic_D;
	float F = plenoptic_F;
	int config = plenoptic_config;
	float d = texture(depth_texture, vec2(xy.x/w, xy.y/h)).x*max_depth;
	

	//find which hexagon the pixel belongs
	//convert to hexagonal basis
	vec2 qr = vec2(0.f,0.f);
	vec2 point = xy - center;
	float side = diam/sqrt(3.f);
	if (config < 0.5f) //horizontal grid
	{
		qr = vec2((sqrt(3.f)/3.f * point.x - 1.f/3.f * point.y) / side, (2.f/3.f * point.y) / side);
	}
	else //vertical grid
	{
		qr = vec2((2.f/3.f * point.x) / side, (-1.f/3.f * point.x  +  sqrt(3.f)/3.f * point.y) / side);
	}
	//round coordinate and find closest hexagon
	vec3 qrs = vec3(qr.x,qr.y,-qr.x-qr.y);
	vec3 qrs_round = vec3(round(qrs.x),round(qrs.y),round(qrs.z));
	vec3 qrs_diff = vec3(abs(qrs.x-qrs_round.x),abs(qrs.y-qrs_round.y),abs(qrs.z-qrs_round.z));
	if (abs(qrs_round.x+qrs_round.y+qrs_round.y) > 0.1){
		if (qrs_diff.x > qrs_diff.y && qrs_diff.x > qrs_diff.z)
			qrs_round.x = -qrs_round.y-qrs_round.z;
		else if (qrs_diff.y > qrs_diff.z)
			qrs_round.y = -qrs_round.x-qrs_round.z;
		else
			qrs_round.z = -qrs_round.x-qrs_round.y;
	}
	qrs_diff = vec3(abs(qrs.x-qrs_round.x),abs(qrs.y-qrs_round.y),abs(qrs.z-qrs_round.z));
	//safe diameter
	//if (qrs_round.x > 0 || qrs_round.x < 0 || qrs_round.y > 3 || qrs_round.y < 0 || qrs_diff.x > 0.3 ||qrs_diff.y > 0.3 ||qrs_diff.z > 0.3)
		//return vec3(-max_depth, 0, 0); 
	//if(d < 400)
	//	return vec3(-max_depth, 0, 0); 

	//back to pixel coordinate for the center
	float cx = 0;
	float cy = 0;
	if (config < 0.5f) //horizontal grid
	{
		cx = side*(sqrt(3.f)*qrs_round.x+sqrt(3.f)/2.f*qrs_round.y)+center.x;
		cy = side*(3.f/2.f*qrs_round.y)+center.y;
	}
	else //vertical grid
	{
		cx = side*(3.f/2.f*qrs_round.x)+center.x;
		cy = side*(sqrt(3.f)/2.f*qrs_round.x+sqrt(3.f)*qrs_round.y)+center.y;
	}
	//if ((cx - xy.x)*(cx - xy.x)+(cy - xy.y)*(cy - xy.y) > (diam-12.0)*(diam-12.0)/4.0)	
	//	return vec3(-1, -1, -1); 
	if (cx-diam/2.0<0.0||cy-diam/2.0<0.0||cx+diam/2.0>w||cy+diam/2.0>h)
		return vec3(-max_depth, 0, 0); 
	if ((xy.x-cx)*(xy.x-cx)+(xy.y-cy)*(xy.y-cy)>diam*diam/9.f)
		return vec3(-max_depth, 0, 0); 
	vs_out.alpha = 1.f-min(1.f,9.f*((xy.x-cx)*(xy.x-cx)+(xy.y-cy)*(xy.y-cy))/(diam*diam));

	//virtual depth 
	float vd = (F-D)*d+F*D;//D(F-d)+dF
	//unprojection
	float x = (vd*(cx - xy.x) + s*(cx-p.x)*(F-d))*pix/(s*F);
	float y = (vd*(cy - xy.y) + s*(cy-p.y)*(F-d))*pix/(s*F);
	// World coordinates
	return vec3(d, x, y); // todo inverse maybe
}

vec3 unproject_xslit() {
	// Image coordinates
	vec2 xy = get_position_from_Vertex_ID(gl_VertexID, w);
	float d = texture(depth_texture, vec2(xy.x/w, xy.y/h)).x*max_depth;

	//pixel
	vec4 pix_4 = vec4(f.x, (xy.x-w*0.5f)/w*f.y, -(xy.y-h*0.5f)/w*f.y, 1.f);
	vec3 pix = vec3(f.x, (xy.x-w*0.5f)/w*f.y, -(xy.y-h*0.5f)/w*f.y);
	float theta_1 = slit_angles.x;
	float theta_2 = slit_angles.y;
	//L1 = (0,0,0,1)^(0,cost1,sint1,1)
	float cost1 = cos(theta_1);
	float sint1 = sin(theta_1);
	vec4 P11 = vec4(0.f, 0.f, 0.f, 1.f);
	vec4 P12 = vec4(0.f, cost1, sint1, 1.0f);
	vec4 L11 = vec4(0.f, 0.f, 0.f, 0.f);
	vec4 L12 = -cost1 * P11;
	vec4 L13 = -sint1 * P11;
	vec4 L14 = (P12 - P11);
	//L2 = (slitdist,0,0,1)^(slitdist,cost2,sint2,1)
	float cost2 = cos(theta_2);
	float sint2 = sin(theta_2);
	vec4 P21 = vec4(slit_dist, 0.f, 0.f, 1.f);
	vec4 P22 = vec4(slit_dist, cost2, sint2, 1.0f);
	vec4 L21 = slit_dist * (P22 - P21);
	vec4 L22 = -cost2 * P21;
	vec4 L23 = -sint2 * P21;
	vec4 L24 = (P22 - P21);
	vec4 L21_ = vec4(0.f, -(L23.w), L22.w, -(L22.z));
	vec4 L22_ = vec4(L23.w, 0.f, -(L21.w), L21.z);
	vec4 L23_ = vec4(-(L22.w), L21.w, 0.f, -(L21.y));
	vec4 L24_ = vec4(L22.z, -(L21.z), L21.y, 0.f);
	//plane L2-pix
	vec4 L2P = vec4(dot(L21_, pix_4), dot(L22_, pix_4), dot(L23_, pix_4), dot(L24_, pix_4));
	//point L1^L2P
	vec4 P_4 = vec4(dot(L11,L2P), dot(L12, L2P), dot(L13, L2P), dot(L14, L2P));
	vec3 P = vec3(P_4.x / P_4.w, P_4.y / P_4.w, P_4.z / P_4.w);
	//ray direction
	vec3 dir = pix-P;
	float l = sqrt(dot(dir,dir));
	dir = dir/l;
	return P+d*dir;
}

void project_equirectangular(vec3 r) {
	// Image coordinates
	vec2 xy = get_position_from_Vertex_ID(gl_VertexID, w);

	// Spherical coordinates
	float n = length(r);
	float phi = atan(r.y, r.x);
	float theta = asin(r.z / n);

	// Image coordinates in [-1, 1]
	float hic = u0 + du_dphi * phi;
	float vic = v0 + dv_dtheta * theta;

	vs_out.uv = vec2(xy.x / w, xy.y / h);
	gl_Position = vec4(hic, vic, 0., 1.);
	vs_out.depth = n;
}

void project_perspective(vec3 r) {
	// Image coordinates
	vec2 xy = get_position_from_Vertex_ID(gl_VertexID, w);

	vec2 uv = vec2(
		-n_f.x * r.y / r.x + n_p.x,
		-n_f.y * r.z / r.x + n_p.y);

	// Image coordinates (in [-1, 1])
	if(r.x > 0){
		gl_Position = vec4(2.0*uv.x/n_w-1.0, -2.0*uv.y/n_h+1.0, 1.f, 1.f);
	}
	else {
		gl_Position = vec4(
				2. * uv.x / n_w - 1.,
			-2. * uv.y / n_h + 1., -1.0, 1.);
	}
	vs_out.uv = vec2(xy.x / w, xy.y / h);
	vs_out.depth = r.x;
}

void project_plenoptic(vec3 r) {
	// Image coordinates
	vec2 xy = get_position_from_Vertex_ID(gl_VertexID, w);
	float diam = n_plenoptic_diameter; //diameter of micro image (pix)
	vec2 center = n_plenoptic_center; //center of central micro image (pix)
	float pix = n_plenoptic_pixelsize; //pixel size (mm)
	float s = n_plenoptic_s; //distance MLA to the sensor (mm)
	float D = n_plenoptic_D; //distance main lens to MLA (mm)
	float F = n_plenoptic_F; //ml focal (mm)
	int config = n_plenoptic_config; //0 horizontal 1 vertical

	// 1- project through main lens
	mat4 K3 = mat4(F,0,0,0, 0,F,0,0, 0,0,F,-1.0, 0,0,0,F);
	vec4 vp = K3*vec4(r.y,r.z,r.x,1.f);
	vp = vp/vp[3];
			
	//2 - find closest micro lens
	//find which hexagon the point(x,y) belongs
	//convert to hexagonal basis
	vec2 qr = vec2(0.f,0.f);
	vec2 point = vec2(n_p.x,n_p.y)*pix + vp.xy - center*pix;
	float side = diam*pix/sqrt(3.f);
	//add shift
	vec3 shift = vec3(0,0,0);
			
	vec3 dir_r = vec3(1,0,-1);
	vec3 dir_tr = vec3(0,1,-1);
	vec3 dir_tl = vec3(-1,1,0);
	for(int radius = 1; radius<n_plenoptic_line+1; radius++) 
	if (n_plenoptic_shift >= 1+3*radius*(radius-1) && n_plenoptic_shift < 1+3*radius*(radius+1)) shift = vec3(0,-radius,radius)+
						min(radius,max(n_plenoptic_shift-((1+3*radius*(radius-1))+radius*0),0))*dir_r+
						min(radius,max(n_plenoptic_shift-((1+3*radius*(radius-1))+radius*1),0))*dir_tr+
						min(radius,max(n_plenoptic_shift-((1+3*radius*(radius-1))+radius*2),0))*dir_tl-
						min(radius,max(n_plenoptic_shift-((1+3*radius*(radius-1))+radius*3),0))*dir_r-
						min(radius,max(n_plenoptic_shift-((1+3*radius*(radius-1))+radius*4),0))*dir_tr-
						min(radius,max(n_plenoptic_shift-((1+3*radius*(radius-1))+radius*5),0))*dir_tl;
	shift.z = -shift.x-shift.y;
			
	if (config < 0.5f) //horizontal grid
	{
		qr = vec2((sqrt(3.f)/3.f * point.x - 1.f/3.f * point.y) / side, (2.f/3.f * point.y) / side);
	}
	else //vertical grid
	{
		qr = vec2((2.f/3.f * point.x) / side, (-1.f/3.f * point.x  +  sqrt(3.f)/3.f * point.y) / side);
	}
	//round coordinate and find closest hexagon
	vec3 qrs = vec3(qr.x,qr.y,-qr.x-qr.y)-shift;
	vec3 qrs_round = vec3(round(qrs.x/n_plenoptic_line)*n_plenoptic_line,round(qrs.y/n_plenoptic_line)*n_plenoptic_line,round(qrs.z/n_plenoptic_line)*n_plenoptic_line);
	vec3 qrs_diff = vec3(abs(qrs.x-qrs_round.x),abs(qrs.y-qrs_round.y),abs(qrs.z-qrs_round.z));
			
	if (qrs_diff.x > qrs_diff.y && qrs_diff.x > qrs_diff.z)
		qrs_round.x = -qrs_round.y-qrs_round.z;
	else if (qrs_diff.y > qrs_diff.z)
		qrs_round.y = -qrs_round.x-qrs_round.z;
	else
		qrs_round.z = -qrs_round.x-qrs_round.y;
	qrs_round = qrs_round+shift;
	//back to mla coordinate for the center
	float cx = 0;
	float cy = 0;
	if (config < 0.5f) //horizontal grid
	{
		cx = side*(sqrt(3.f)*qrs_round.x+sqrt(3.f)/2.f*qrs_round.y)+center.x*pix;
		cy = side*(3.f/2.f*qrs_round.y)+center.y*pix;
	}
	else //vertical grid
	{
		cx = side*(3.f/2.f*qrs_round.x)+center.x*pix;
		cy = side*(sqrt(3.f)/2.f*qrs_round.x+sqrt(3.f)*qrs_round.y)+center.y*pix;
	}

	//3 - go in MLA coordinates
	vp = vp+vec4(n_p.x*pix-cx,n_p.y*pix-cy,D,0.0f);
	//4 - project in pixels
	//projection matrix for lenslet
	mat3 K1 = mat3(-s/pix,0.f,0.f, 0.f,-s/pix,0.f, cx/pix,cy/pix,1.f);
	vec3 pt = K1*vp.xyz;
	pt = pt/pt.z;
			
	vec2 uv = vec2(
		pt.x,
		pt.y);

	vec2 dist = vec2(uv.x-cx/pix,uv.y-cy/pix);
	if (dist.x*dist.x+dist.y*dist.y > diam*diam/3.9)//side*side/pix/pix) //todo check with hexagnal coordinates
		r.x = -10.f;

	// 5- Image coordinates (in [-1, 1])
	if(r.x > 0){
		gl_Position = vec4(2.0*uv.x/n_w-1.0, -2.0*uv.y/n_h+1.0, 1.f, 1.f);
	}
	else {
		gl_Position = vec4(
				2. * uv.x / n_w - 1.,
			-2. * uv.y / n_h + 1., -1.0, 1.);
	}
	vs_out.uv = vec2(xy.x / w, xy.y / h);
	vs_out.depth = r.x;
}

void project_xslit(vec3 r) {
	// Image coordinates
	vec2 xy = get_position_from_Vertex_ID(gl_VertexID, w);

	vec4 r_hom = vec4 (r.x,r.y,r.z,1.f);

	float u = dot(r_hom, M1*r_hom);
	float v = dot(r_hom, M2*r_hom);
	float t = dot(r_hom, M3*r_hom);

	float alpha = 1.f;

	vec2 uv = vec2(	u/t, v/t);

	// Image coordinates (in [-1, 1])
	if(r.x > 0){
		gl_Position = vec4(alpha*uv.x, -uv.y*n_w/n_h, 1.f, 1.f);
	}
	else {
		gl_Position = vec4(alpha*uv.x, -uv.y*n_w/n_h, -1.f, 1.f);
	}
	vs_out.uv = vec2(xy.x / w, xy.y / h);
	vs_out.depth = r.x;
}

void project_ortho(vec3 r) {
	// Image coordinates
	vec2 xy = get_position_from_Vertex_ID(gl_VertexID, w);

	vec2 uv = vec2(	orthoRatio*r.y, orthoRatio*r.z);

	// Image coordinates (in [-1, 1])
	if(r.x > 0){
		gl_Position = vec4(-uv.x, uv.y*n_w/n_h, 1.f, 1.f);
	}
	else {
		gl_Position = vec4(-uv.x, uv.y*n_w/n_h, -1.0, 1.f);
	}
	vs_out.uv = vec2(xy.x / w, xy.y / h);
	vs_out.depth = r.x;
}

void main(void)
{
	vs_out.alpha = 1.f;
	vec3 eucl;
	if (projection_in == 1)
		eucl = unproject_equirectangular();
	else if (projection_in == 2)
		eucl = unproject_plenoptic();
	else if (projection_in == 3)
		eucl = unproject_xslit();
	else
		eucl = unproject_perspective();
	vs_out.pos_in = eucl;

	eucl = R * eucl + t;

	vs_out.pos_out = eucl;
	if (projection_out == 1)
		project_equirectangular(eucl);
	else if (projection_out == 2)
		project_plenoptic(eucl);
	else if (projection_out == 3)
		project_xslit(eucl);
	else if (projection_out == 4)
		project_ortho(eucl);
	else
		project_perspective(eucl);
}