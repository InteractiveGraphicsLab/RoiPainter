#version 120
uniform sampler3D u_img3_vol ;
uniform sampler3D u_img3_mask;
uniform sampler1D u_img1_mskC;
uniform vec4      u_texCdOfst  ; //(x,y,z,0)
uniform vec4      u_eyePos     ;

varying vec3 worldCoord;


vec3 calcGradDir( const float pivC, vec3  texCd     )
{
  float px = pivC - texture3D( u_img3_vol, texCd + u_texCdOfst.xww).x+ 0.001;
  float py = pivC - texture3D( u_img3_vol, texCd + u_texCdOfst.wxw).x;
  float pz = pivC - texture3D( u_img3_vol, texCd + u_texCdOfst.wwx).x;
  return normalize( vec3( px, py,pz ) );
}


const vec3  lightPos = vec3( 5000, 5000, 1000);
const vec3  Ks       = vec3( 0.6 , 0.6 , 0.6 );
const float Shin     = 128;

vec3  phogShading( const vec3 objPos, const vec3 baseColor, const vec3 N)
{
  vec3 L = normalize( lightPos - objPos );
  vec3 V = normalize( u_eyePos - objPos );
  vec3 R = normalize( 2 * dot( L, N ) * N - L );

  float diffK =      abs( dot(N,L) )        ;
  float specK = pow( abs( dot(R,V) ), Shin );

  return (diffK + 0.2) * baseColor + specK * Ks ; 
}


const float COEF_1_255_2   = 0.00196;


void main(void)
{
  float imgI    = texture3D( u_img3_vol , gl_TexCoord[0].xyz ).x;
  float maskID  = texture3D( u_img3_mask, gl_TexCoord[0].xyz ).x;
  vec4  color   = texture1D( u_img1_mskC, maskID + COEF_1_255_2).xyzw;

  gl_FragColor.xyz = 0.8 * color.xyz + 0.2 * vec3( imgI, imgI, imgI );
  gl_FragColor.w   = color.w ;

  vec3 N = calcGradDir( imgI, gl_TexCoord[0].xyz ) ;
  gl_FragColor.xyz = phogShading( worldCoord, gl_FragColor.xyz, N );
}

