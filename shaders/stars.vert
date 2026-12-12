layout(binding=2) uniform sampler2D paths;
out vec3 energy;
out float size;
void main(){
    uint id=uint(gl_VertexID);
    vec3 h=hash3(uvec3(id,uint(seed),17));
    vec3 v=hash3(uvec3(id,29,uint(seed)));
    vec3 g=hash3(uvec3(13,id,uint(seed)));
    vec3 p;
    float flux,temp=3200.+v.y*6900.;
    if(scene==2){
        float r=.014+1.25*pow(h.x,1.31);
        float a=armAngle(r)+PI*float(id%2u)+(.85-r*.48)*(v.x+g.z+h.y-1.5);
        bool fieldStar=g.x<.39;
        if(fieldStar||morph==1||morph==3)a=h.y*6.283185;
        p.xz=r*vec2(cos(a),sin(a));
        p.y=warp(p.xz)+(v.z+h.z+g.y-1.5)*(fieldStar?.076:.028);
        if(morph==1)p=normalize(h-.5)*1.33*pow(v.z,2.)*vec3(1.,.63,1.);
        if(morph==3)p+=.24*soft(p*3.).xyz;
        temp=(fieldStar||morph==1)?3500.+3900.*v.y:7000.+9000.*v.y;
        flux=(.00048+.056*pow(g.x,84.)+.13*pow(g.y,150.))*(1.-smoothstep(.82,1.24,r));
    }else{
        p=(h-.5)*vec3(13.,10.,15.);
        flux=.008+4.*pow(v.x,32.)+33.*pow(v.x,630.);
        if(scene==1){
            if(g.x<.32) p=beacon[id%4u]+(h-.5)*(1.+5.*v.y);
            if(id<4u){p=beacon[id];flux=345.;temp=id==1u?4900.:10800.;}
        }else p*=3.;
    }
    vec3 delta=p-eye;
    float z=dot(delta,forwardDir);
    vec2 ndc=vec2(dot(rightDir,delta)*frame.y/frame.x,dot(upDir,delta))/(z*frame.z);
    gl_Position=vec4(2.,2.,2.,1.);
    gl_PointSize=1.;
    if(z<=.0001 || any(greaterThan(abs(ndc),vec2(1.15))))return;
    vec4 path=textureLod(paths,ndc*.5+.5,0.);
    float dist=length(delta);
    float T;
    if(scene==4)T=dist<path.x?1.:0.;
    else{
        vec2 bounds=volumeRange(delta/dist);
        float s=4.*sat((dist-bounds.x)/max(bounds.y,.0001));
        int k=min(3,int(s));
        T=mix(vec4(1.,path.xyz)[k],path[k],s-float(k));
    }
    float brightness=flux*T/(len2(delta)+(scene==2?.00012:.035));
    // Let the brighter tail resolve before faint members, without a distance cut.
    if(scene==2)brightness*=mix(1.55,.6,smoothstep(.13,.6,abs(eye.y)));
    if(brightness<.00035)return;
    size=clamp(3.+sqrt(brightness)*3.,3.,85.)*max(1.,frame.y/1440.);
    energy=thermal(temp)*min(150.,brightness);
    gl_Position=vec4(ndc-jitter()*2./frame.xy,0.,1.);
    gl_PointSize=size;
}
