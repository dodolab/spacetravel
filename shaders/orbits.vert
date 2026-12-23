noperspective out float crossLine;
out float lineDepth;
out vec4 lineColor;
void main(){
    gl_Position=gl_Vertex;
    crossLine=gl_MultiTexCoord0.x;
    lineDepth=gl_MultiTexCoord0.y;
    lineColor=gl_Color;
}
