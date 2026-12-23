uniform vec3 forwardDir,rightDir,upDir,frame,solarEye;
uniform int worldCount;
uniform vec3 offsets[8],materials[8];
uniform float radii[8];
noperspective in float crossLine;
in float lineDepth;
in vec4 lineColor;
layout(location=0) out vec4 color;
mat2 spin(float a){return mat2(cos(a),sin(a),-sin(a),cos(a));}
float surface(vec3 o,vec3 d,vec3 axes){
    vec3 origin=o/axes,ray=normalize(d/axes);
    float start=dot(origin,ray),b2=dot(cross(origin,ray),cross(origin,ray));
    return start<0.&&b2<1.?(-start-sqrt(1.-b2))/length(d/axes):1.e30;
}
void main(){
    vec2 uv=(gl_FragCoord.xy-.5*frame.xy)*2.*frame.z/frame.y;
    vec3 d=normalize(forwardDir+uv.x*rightDir+uv.y*upDir);
    float depth=lineDepth/max(.000001,dot(d,forwardDir));
    if(surface(solarEye,d,vec3(1.))*695700.<depth)discard;
    float coverage=1.-smoothstep(.15,.95,abs(crossLine));
    for(int k=0;k<worldCount;k++){
        int id=int(materials[k].x);vec3 o=offsets[k],ray=d;
        mat2 pole=spin(materials[k].y);o.xy=pole*o.xy;ray.xy=pole*ray.xy;
        vec3 axes=vec3(1.);
        if(id==9)axes.y=.935;if(id==14)axes.y=.902;
        if(id==18||id==20)axes.y=.978;if(id==8)axes.y=.925;
        if(id==6||id==7)axes=vec3(1.21,.81,.93);
        if(surface(o,ray,axes)*radii[k]<depth)discard;
        if((id==14||id==18)&&abs(ray.y)>.00001){
            float t=-o.y/ray.y,r=length((o+t*ray).xz);
            if(t>0.&&t*radii[k]<depth){
                if(id==14&&r>1.205&&r<2.31&&!(r>1.96&&r<2.012))coverage*=.35;
                if(id==18&&abs(r-1.99)<.007)coverage*=.7;
            }
        }
    }
    float alpha=lineColor.a*coverage;
    color=vec4(lineColor.rgb*alpha,alpha);
}
