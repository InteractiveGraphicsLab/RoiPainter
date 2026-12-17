#version 120
uniform sampler3D u_img3_vol ;
uniform sampler3D u_img3_gMag;

uniform bool      u_gMag       ;

void main(void)
{
  float imgI;
  if( u_gMag ) imgI = texture3D(u_img3_gMag, gl_TexCoord[0].xyz).x;
  else         imgI = texture3D(u_img3_vol , gl_TexCoord[0].xyz).x;
  gl_FragColor = vec4(imgI, imgI, imgI, 1 );
}
