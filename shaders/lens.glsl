// Schwarzschild radius = 1. The orbit lies in the plane of the ray and the origin.
vec2 slope(vec2 state){return vec2(state.y,state.x*(1.5*state.x-1.));}
vec2 advanceOrbit(vec2 u,float stepAngle){
    vec2 a=slope(u),b=slope(u+a*stepAngle*.5);
    vec2 c=slope(u+b*stepAngle*.5),d=slope(u+c*stepAngle);
    return u+stepAngle*(a+2.*(b+c)+d)/6.;
}
vec4 disk(vec3 ray,float r,float angularMomentum,float redshift,float delay){
    float inward=smoothstep(2.95,3.48,r);
    float boundary=inward*(1.-smoothstep(10.,18.,r));
    float omega=inversesqrt(2.*r*r*r);
    float factor=sqrt(1.-1.5/r)*redshift/(1.+angularMomentum*omega);
    float t=clockTime*5.-delay*.37;
    vec2 a=spin(t*omega)*normalize(ray.xz);
    float x=log(r);
    vec3 q=vec3(a*3.,x*21.);
    float broad=fractal(q+vec3(.012*t,0.,0.),5);
    float strands=fractal(vec3(a*11.,x*145.+broad*2.),5);
    float grain=fractal(vec3(a*42.,x*405.+broad*3.+strands),4);
    float structure=exp(.82*broad+.87*strands+.42*grain);
    float temp=5500.*pow(3.6/r,.73)*pow(max(.001,1.-sqrt(3./r))/.19,.25);
    float gTemp=temp*factor;
    float brightness=pow(gTemp/4550.,4.)*structure;
    vec3 color=thermal(max(1100.,gTemp))*vec3(1.,.72,.48);
    float opacity=boundary*(.62+.34*sat(structure));
    return vec4(color*brightness*1.45,opacity);
}
vec3 lensScene(vec3 d){
    float R=length(eye),u0=1./R;
    vec3 radial=eye*u0;
    float mu=dot(d,radial);
    vec3 lateral=d-mu*radial;
    float sint=max(1e-6,length(lateral));
    vec3 tangent=lateral/sint;
    float lapse=sqrt(1.-u0);
    float lambda=cross(radial,d).y*R/lapse;
    vec2 state=vec2(u0,-mu*u0*lapse/sint);
    float stepAngle=quality==0?.113:quality==1?.066:.037;
    vec3 result=vec3(0.);
    float alpha=1.,phi=0.,delay=0.;
    vec3 p=radial;
    for(int i=0;i<420;i++){
        // Resolve plane crossings at large radius and near radial incidence.
        float h=min(stepAngle,.34*max(state.x,.045)/max(.001,abs(state.y)));
        vec2 next=advanceOrbit(state,h);
        vec3 q=cos(phi+h)*radial+sin(phi+h)*tangent;
        if((p.y>=0.)!=(q.y>=0.)){
            float f=p.y/(p.y-q.y);
            float u=advanceOrbit(state,h*f).x;
            if(u>1./18. && u<1./2.95){
                vec4 mat=disk(mix(p,q,f),1./u,lambda,1./lapse,delay);
                result+=alpha*mat.a*mat.rgb;
                alpha*=1.-mat.a;
            }
        }
        if(next.x<=0.){
            float exitAngle=phi+h*state.x/(state.x-next.x);
            vec3 background=cos(exitAngle)*radial+sin(exitAngle)*tangent;
            result+=alpha*sky(background)*.52;
            break;
        }
        if(next.x>=1.||phi>14.||alpha<.003)break;
        delay+=h*sqrt(1.+sq(state.y/state.x))/state.x;
        phi+=h;state=next;p=q;
    }
    return result;
}
