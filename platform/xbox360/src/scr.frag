#version 450
// Filtros de imagem (sharp bilinear / bilinear / nearest) e efeitos de tela de tubo (scanlines, slot mask, aperture
// grille, LCD) mais curvatura, saturacao, brilho e contraste. Tudo em um shader so, escolhido por constantes.
// (cada variavel recebe um valor so: o compilador do xsdk recusa locais gravados mais de uma vez)
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 o_color;
layout(set = 0, binding = 0) uniform sampler2D u_texture;

layout(push_constant) uniform Push {
	vec4 src;   // x,y: tamanho mostrado (pixels do jogo)  z,w: tamanho da textura
	vec4 geo;   // x,y: tamanho do retangulo na tela (px)  z: primeira linha usada  w: filtro (0 sharp, 1 bilinear, 2 nearest)
	vec4 fx;    // x: efeito (0 off,1 scan,2 slot,3 aperture,4 lcd)  y: forca das scanlines  z: curvatura  w: mascara
	vec4 col;   // x: saturacao  y: brilho  z: contraste  w: reservado
} pc;

#define eq(t, k) (1.0 - min(1.0, abs((t) - (k))))   // sem funcoes: o compilador do xsdk nao chama

void main()
{
	float curv = pc.fx.z;
	vec2 c0 = v_uv * 2.0 - 1.0;
	// curvatura de barril
	float cx1 = c0.x * (1.0 + curv * 0.10 * c0.y * c0.y);
	float cy1 = c0.y * (1.0 + curv * 0.14 * cx1 * cx1);
	vec2 c1 = vec2(cx1, cy1) * (1.0 - curv * 0.05);
	vec2 r0 = c1 * 0.5 + 0.5;
	float inside = step(0.0, r0.x) * step(r0.x, 1.0) * step(0.0, r0.y) * step(r0.y, 1.0);
	vec2 r = clamp(r0, vec2(0.0, 0.0), vec2(1.0, 1.0));

	vec2 p = vec2(r.x * pc.src.x, r.y * pc.src.y + pc.geo.z);
	vec2 sc = vec2(pc.geo.x / pc.src.x, pc.geo.y / pc.src.y);
	float fy = fract(p.y);

	// sharp bilinear (rsn8887/Themaister): so mistura na borda do pixel
	float sharp = eq(pc.geo.w, 0.0);
	// (a largura da mistura e' um pixel da tela: plano no meio do pixel do jogo, rampa so na borda)
	vec2 scm = max(sc, vec2(1.0, 1.0));
	vec2 cd = fract(p) - 0.5;
	vec2 rr = 0.5 - 0.5 / scm;
	vec2 qs = floor(p) + 0.5 + (max(cd - rr, vec2(0.0, 0.0)) + min(cd + rr, vec2(0.0, 0.0))) * scm;
	vec2 q0 = mix(p, qs, sharp);
	// nunca alem do centro do primeiro/ultimo pixel mostrado: o resto da textura (512x256) tem sobras de outros quadros
	vec2 qlo = vec2(0.5, pc.geo.z + 0.5);
	vec2 qhi = vec2(pc.src.x - 0.5, pc.geo.z + pc.src.y - 0.5);
	vec2 q = min(max(q0, qlo), qhi);
	vec3 tex = texture(u_texture, q / pc.src.zw).rgb;

	float t = pc.fx.x;
	float s = pc.fx.y;
	float m = pc.fx.w;
	float tube = eq(t, 1.0) + eq(t, 2.0) + eq(t, 3.0);

	// scanlines: perfil de feixe gaussiano por linha do jogo
	float d = fy - 0.5;
	float beam = mix(1.0, exp(-d * d * 14.0), s * tube);
	vec3 scan = tex * (beam * (1.0 + s * 0.45 * tube));

	// mascaras de fosforo (coordenada em pixels da tela)
	vec2 px = r * pc.geo.xy;
	float row = floor(px.y * 0.5);
	float odd = row - 2.0 * floor(row * 0.5);
	float ox = px.x + odd * 1.5 * eq(t, 2.0);
	float cxm = floor(ox);
	float tri = cxm - 3.0 * floor(cxm / 3.0);
	vec3 tm = vec3(eq(tri, 0.0), eq(tri, 1.0), eq(tri, 2.0));
	float masked = eq(t, 2.0) + eq(t, 3.0);
	vec3 mask = mix(vec3(1.0, 1.0, 1.0), tm * 2.2 + vec3(0.1, 0.1, 0.1), m * masked);
	vec3 masked_rgb = scan * mask;

	// LCD: grade entre os pixels do jogo
	float gx = abs(fract(p.x) - 0.5) * 2.0;
	float gy = abs(fy - 0.5) * 2.0;
	float grid = 1.0 - max(smoothstep(0.82, 1.0, gx), smoothstep(0.82, 1.0, gy));
	float lcd = eq(t, 4.0);
	vec3 lcd_rgb = masked_rgb * (mix(1.0, mix(1.0, grid, 0.55 + 0.45 * s), lcd) * (1.0 + 0.25 * m * lcd));

	// vinheta suave junto com a curvatura
	vec2 vv = r * 2.0 - 1.0;
	float vig = 1.0 - curv * 0.35 * dot(vv, vv) * 0.5;
	vec3 lit = lcd_rgb * vig;

	// cor
	float lum = dot(lit, vec3(0.299, 0.587, 0.114));
	vec3 sat = mix(vec3(lum, lum, lum), lit, pc.col.x);
	vec3 con = (sat - 0.5) * pc.col.z + 0.5;
	vec3 fin = clamp(con * pc.col.y, vec3(0.0, 0.0, 0.0), vec3(1.0, 1.0, 1.0));
	o_color = vec4(fin * inside, 1.0);
}
