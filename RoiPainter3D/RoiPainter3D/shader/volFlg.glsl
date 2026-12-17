#version 120
uniform sampler3D u_img3_vol ;
uniform sampler3D u_img3_gMag ;
uniform sampler1D u_img1_tf  ;
uniform sampler1D u_img1_psu ;

uniform float     u_alpha      ;
uniform bool      u_doPsuedo   ;
uniform bool      u_useGMag    ;
uniform vec4      u_texCdOfst  ; //(x,y,z,0)

varying vec3 worldCoord;


vec3 calcGradDir( const float pivC, vec3  texCd     )
{
  float px = pivC - texture3D( u_img3_vol, texCd + u_texCdOfst.xww).x+ 0.001;
  float py = pivC - texture3D( u_img3_vol, texCd + u_texCdOfst.wxw).x;
  float pz = pivC - texture3D( u_img3_vol, texCd + u_texCdOfst.wwx).x;
  return normalize( vec3( px, py,pz ) );
}


const vec3  lightPos = vec3( 5000, 5000, 1000);

vec3  phogShading( const vec3 objPos, const vec3 baseColor, const vec3 N)
{
  vec3 L = normalize( lightPos - objPos );
  float diffK = abs( dot(N,L) )        ;
  return (diffK + 0.2) * baseColor;
}



void main(void)
{
  float imgI  = texture3D( u_img3_vol , gl_TexCoord[0].xyz ).x;

  if( u_doPsuedo ) gl_FragColor.xyz = texture1D( u_img1_psu, imgI ).xyz;
  else               gl_FragColor.xyz = vec3( imgI, imgI, imgI );

  vec3 N = calcGradDir( imgI, gl_TexCoord[0].xyz ) ;
  gl_FragColor.xyz = phogShading( worldCoord, gl_FragColor.xyz, N );
  gl_FragColor.w   = u_alpha * texture1D( u_img1_tf, imgI ).x;
  if( u_useGMag )
  {
    float imgGM = texture3D( u_img3_gMag, gl_TexCoord[0].xyz ).x;
    gl_FragColor.w *= texture1D( u_img1_tf, imgGM ).y;
  }
}





