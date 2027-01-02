// World geometry uses the same font reader and bitmap atlas as canvas text.
#include "WhiskUI/objects/Text2D.h"
#include "objects/Mesh.h"
#include "objects/Materials.h"
#include "objects/Textures.h"
#include "render/RenderOptions.h"
#include <algorithm>
#include <limits>
#include "WhiskUI/io/TextCarets.h"

namespace whiskTextGeometry {
struct TextMeshData {
    std::vector<Vector3> points, normals;
    std::vector<float> uv;
    std::vector<MeshFace> faces;

    void polygon(const Vector3* p, int count, const float* coords = NULL) {
        const Vector3 n = Vector3::Cross(p[1]-p[0],p[count-1]-p[0]).Normalized();
        MeshFace f;
        for (int i=0; i<count; ++i) {
            f.idx.push_back((int)points.size());
            points.push_back(p[i]); normals.push_back(n);
            uv.push_back(coords ? coords[2*i] : p[i].x);
            uv.push_back(coords ? coords[2*i+1] : p[i].y);
        }
        faces.push_back(f);
    }
    bool finish(Mesh* out, Material* material) {
        if (faces.empty() || points.size()-1 > std::numeric_limits<MeshIndex>::max()) return false;
        delete[] out->vertex; delete[] out->normals; delete[] out->uv; delete[] out->vertexColor; delete[] out->faces;
        const size_t n=points.size();
        out->vertexSize=(int)n; out->vertex=new GLfloat[n*3]; out->normals=new GLbyte[n*3];
        out->uv=new GLfloat[n*2]; out->vertexColor=new GLubyte[n*4];
        memcpy(out->uv,&uv[0],n*2*sizeof(float)); memset(out->vertexColor,255,n*4);
        for(size_t i=0;i<n;++i) {
            out->vertex[i*3]=points[i].x; out->vertex[i*3+1]=points[i].y; out->vertex[i*3+2]=points[i].z;
            out->normals[i*3]=(GLbyte)(normals[i].x*127); out->normals[i*3+1]=(GLbyte)(normals[i].y*127);
            out->normals[i*3+2]=(GLbyte)(normals[i].z*127);
        }
        std::vector<MeshIndex> tris;
        for(size_t i=0;i<faces.size();++i) for(size_t j=2;j<faces[i].idx.size();++j) {
            tris.push_back(faces[i].idx[0]); tris.push_back(faces[i].idx[j-1]); tris.push_back(faces[i].idx[j]);
        }
        out->facesSize=(int)tris.size(); out->faces=new MeshIndex[tris.size()];
        std::copy(tris.begin(),tris.end(),out->faces); out->faces3d.swap(faces);
        MaterialGroup g; g.material=material ? material : MaterialDefault; g.startDrawn=0; g.indicesDrawnCount=out->facesSize;
        out->materialsGroup.assign(1,g); out->posRep.clear(); out->ComputeBorders(); ++out->geoVersion;
        return true;
    }
};
struct TextSegment {
    Vector3 a,b;
    TextSegment(Vector3 start,Vector3 end):a(start),b(end){}
    float xAt(float y) const { return a.x+(b.x-a.x)*((y-a.y)/(b.y-a.y)); }
};
typedef std::vector<Vector3> GlyphLoop;

static void drawOutline(TextMeshData& mesh, stbtt_fontinfo& font,unsigned cp,int steps,
                         float x,float y,float scale,float depth,bool bold,bool italic) {
    stbtt_vertex* path=NULL;
    const int count=stbtt_GetCodepointShape(&font,cp,&path);
    const float boldOffset=bold?0.018f/stbtt_ScaleForPixelHeight(&font,1):0;
    std::vector<GlyphLoop> loops;
    Vector3 prev;
    for(int i=0;i<count;++i) {
        const stbtt_vertex& v=path[i];
        const Vector3 end(v.x,v.y,0), c(v.cx,v.cy,0), d(v.cx1,v.cy1,0);
        if(v.type==STBTT_vmove) { loops.push_back(GlyphLoop()); loops.back().push_back(end); }
        else if(!loops.empty()) {
            const int segments=v.type==STBTT_vline?1:steps;
            for(int j=1;j<=segments;++j) {
                float t=(float)j/segments, u=1-t;
                Vector3 p=end;
                if(v.type==STBTT_vcurve) p=prev*(u*u)+c*(2*u*t)+end*(t*t);
                if(v.type==STBTT_vcubic) p=prev*(u*u*u)+c*(3*u*u*t)+d*(3*u*t*t)+end*(t*t*t);
                loops.back().push_back(p);
            }
        }
        prev=end;
    }
    if(path) stbtt_FreeShape(&font,path);
    std::vector<TextSegment> edges; std::vector<float> levels;
    for(size_t k=0;k<loops.size();++k) {
        GlyphLoop& loop=loops[k];
        if(loop.size()>1 && loop.front().x==loop.back().x && loop.front().y==loop.back().y) loop.pop_back();
        if(loop.size()<3) continue;
        GlyphLoop p;
        for(size_t j=0;j<loop.size();++j) {
            Vector3 a=loop[j];
            if(bold) {
                const Vector3 tangent=(a-loop[(j+loop.size()-1)%loop.size()]).Normalized()+
                                     (loop[(j+1)%loop.size()]-a).Normalized();
                Vector3 n(-tangent.y,tangent.x,0);
                a=a+n.Normalized()*boldOffset;
            }
            p.push_back(Vector3(x+scale*(a.x+(italic?0.20f*a.y:0)),y+scale*a.y,depth));
        }
        for(size_t j=0;j<p.size();++j) {
            Vector3 a=p[j],b=p[(j+1)%p.size()];
            if(a.x==b.x && a.y==b.y) continue;
            levels.push_back(a.y);
            if(a.y!=b.y) edges.push_back(TextSegment(a,b));
            if(depth>0) {
                Vector3 side[]={a,b,Vector3(b.x,b.y,0),Vector3(a.x,a.y,0)};
                // TrueType exterior runs clockwise. Outward faces are to its left.
                mesh.polygon(side,4);
            }
        }
    }
    std::sort(levels.begin(),levels.end()); levels.erase(std::unique(levels.begin(),levels.end()),levels.end());
    for(size_t k=1;k<levels.size();++k) {
        float lo=levels[k-1],hi=levels[k],mid=(lo+hi)*0.5f;
        std::vector<std::pair<float,size_t> > cuts;
        for(size_t i=0;i<edges.size();++i) {
            const TextSegment& e=edges[i];
            if(mid>std::min(e.a.y,e.b.y) && mid<std::max(e.a.y,e.b.y)) cuts.push_back(std::make_pair(e.xAt(mid),i));
        }
        std::sort(cuts.begin(),cuts.end());
        int winding=0; size_t left=0;
        for(size_t j=0;j<cuts.size();++j) {
            size_t idx=cuts[j].second; const TextSegment& r=edges[idx];
            if(!winding) left=idx;
            winding+=(r.b.y>r.a.y?1:-1);
            if(winding) continue;
            const TextSegment& l=edges[left];
            Vector3 cap[4]; int n=0;
            cap[n++]=Vector3(l.xAt(lo),lo,depth);
            if(r.xAt(lo)>cap[0].x+1e-7f) cap[n++]=Vector3(r.xAt(lo),lo,depth);
            cap[n++]=Vector3(r.xAt(hi),hi,depth);
            if(l.xAt(hi)<cap[n-1].x-1e-7f) cap[n++]=Vector3(l.xAt(hi),hi,depth);
            if(n<3) continue;
            mesh.polygon(cap,n);
            if(depth>0) { std::reverse(cap,cap+n); for(int h=0;h<n;++h) cap[h].z=0; mesh.polygon(cap,n); }
        }
    }
}
struct TextShapeSlot {
    Mesh* mesh;
    std::string text,path,fallback,bitmap;
    bool solid,bold,italic,ready;
    float size,depth,steps,spacing,lineSpacing; int alignH,alignV;
    TextShapeSlot():mesh(NULL),ready(false){}
    ~TextShapeSlot(){ delete mesh; }
    bool matches(const Text2D& t,float r) const {
        return ready && text==t.text && path==t.source && fallback==t.outlineFallback && bitmap==t.fontBitmap && solid==t.solid &&
               bold==t.bold && italic==t.italic && size==t.size && depth==t.depth && steps==r &&
               spacing==t.spacing && lineSpacing==t.lineSpacing && alignH==t.alignH && alignV==t.alignV;
    }
    void record(const Text2D& t,float r) {
        ready=true; text=t.text; path=t.source; fallback=t.outlineFallback; bitmap=t.fontBitmap; solid=t.solid; bold=t.bold; italic=t.italic;
        size=t.size;depth=t.depth;steps=r;spacing=t.spacing;lineSpacing=t.lineSpacing;alignH=t.alignH;alignV=t.alignV;
    }
};
}
using whiskTextGeometry::TextMeshData;
using whiskTextGeometry::TextShapeSlot;
using whiskTextGeometry::drawOutline;

struct WorldTextCache {
    Texture atlas;
    Material sprite;
    TextShapeSlot preview,render;
    std::vector<TextCaret> carets;
    bool editing;
    WorldTextCache():sprite("Text sprite",true),editing(false) {
        sprite.texture=&atlas; sprite.textureOn=true; sprite.transparent=true; sprite.lighting=false;
        sprite.culling=false; sprite.repeat=false; sprite.alphaTest=1.0f/255.0f;
    }
};
std::string Text2D::DefaultFontFolder() {
#if defined(W3D_SYMBIAN) && !defined(W3D_GAME_RUNTIME)
    extern std::string g_skinDir;
    return g_skinDir+"fonts/";
#else
    const std::string& root=w3dFileSystem::GetResDir();
    return (root.empty()?std::string():root+"/")+"fonts/";
#endif
}
std::string Text2D::OutlinePath() const {
    if(!source.empty()) return source;
    if(!outlineFallback.empty()) return outlineFallback;
    return DefaultFontFolder()+"LiberationSans-Regular.ttf";
}
Text2D::~Text2D(){ delete worldCache; }
void Text2D::CopyText(const Text2D& t) {
    text=t.text; size=t.size;alignH=t.alignH;alignV=t.alignV;memcpy(color,t.color,sizeof(color));palColor=t.palColor;
    source=t.source;fontBitmap=t.fontBitmap;type=t.type;decimals=t.decimals;lines=t.lines;autoSize=t.autoSize;
    outlineFallback=t.outlineFallback;solid=t.solid;bold=t.bold;italic=t.italic;depth=t.depth;resolution=t.resolution;
    renderResolution=t.renderResolution;spacing=t.spacing;lineSpacing=t.lineSpacing;material=t.material;textValues=t.textValues;
}
bool Text2D::BuildTextMesh(Mesh* out,bool finalRender) {
    if(!out || !(size>0)) return false;
    if(!worldCache) worldCache=new WorldTextCache;
    const bool trackCarets=worldCache->editing && !finalRender;
    if(trackCarets) worldCache->carets.clear();
    const bool extruded=solid && !InCanvas();
    const int steps=(int)std::max(1.0f,std::min(32.0f,finalRender?renderResolution:resolution));
    stbtt_fontinfo font; std::vector<unsigned char> bytes; w3dui::W3dTextAtlas* atlas=NULL;
    float scale,ascent,lh;
    if(extruded) {
        if(!w3dFileSystem::ReadFileBytes(OutlinePath(),bytes) || bytes.size()<12) return false;
        int off=stbtt_GetFontOffsetForIndex(&bytes[0],0);
        if(off<0 || (size_t)off>=bytes.size() || !stbtt_InitFont(&font,&bytes[0],off)) return false;
        scale=stbtt_ScaleForPixelHeight(&font,size); int asc,desc,gap; stbtt_GetFontVMetrics(&font,&asc,&desc,&gap);
        ascent=asc*scale; lh=(asc-desc+gap)*scale;
    } else {
        atlas=fontBitmap.empty()?NULL:Font2DGet(fontBitmap);
        if(!atlas) atlas=Font2DGet(source);
        if(!atlas) return false;
        scale=size/atlas->fontPx; ascent=atlas->ascent*scale; lh=atlas->lineH*scale;
        if(!worldCache) worldCache=new WorldTextCache;
        worldCache->atlas.iID=atlas->tex;worldCache->atlas.width=atlas->atlasW; worldCache->atlas.height=atlas->atlasH;
        worldCache->sprite.filtered=!atlas->pixelPerfect; worldCache->sprite.mix=atlas->mix;
    }
    typedef std::vector<unsigned> Line;
    std::vector<Line> rows(1);
    for(const char* p=text.c_str();*p;) {
        unsigned cp=w3dui::W3dTextAtlas::NextCp(p);
        if(cp=='\n') rows.push_back(Line()); else if(cp!='\r') rows.back().push_back(cp);
    }
    float height=size+(rows.size()-1)*lh*lineSpacing;
    float y=(alignV==1?height*0.5f:alignV==2?height:0)-ascent;
    TextMeshData mesh;
    size_t offset=0;
    for(size_t i=0;i<rows.size();++i,y-=lh*lineSpacing) {
        std::vector<float> advances; float width=0;
        for(size_t j=0;j<rows[i].size();++j) {
            unsigned cp=rows[i][j]; int adv=0;
            if(extruded) { int bearing;stbtt_GetCodepointHMetrics(&font,cp,&adv,&bearing);
                if(j+1<rows[i].size()) adv+=stbtt_GetCodepointKernAdvance(&font,cp,rows[i][j+1]);
            } else { const w3dui::W3dAtlasGlyph* g=atlas->Glyph(cp); if(g) adv=g->advance; }
            float a=adv*scale*spacing; width+=a; advances.push_back(a);
        }
        float x=alignH==1?-width*0.5f:alignH==2?-width:0;
        for(size_t j=0;j<rows[i].size();x+=advances[j++]) {
            if(trackCarets) {
                worldCache->carets.push_back(TextCaret(offset,(unsigned)i,x,y+ascent,-size));
                while(offset<text.size() && text[offset]=='\r') ++offset;
                if(offset<text.size()) ++offset;
                while(offset<text.size() && ((unsigned char)text[offset]&0xc0)==0x80) ++offset;
            }
            unsigned cp=rows[i][j];
            if(extruded) drawOutline(mesh,font,cp,steps,x,y,scale,std::max(0.0f,depth),bold,italic);
            else {
                const w3dui::W3dAtlasGlyph* g=atlas->Glyph(cp); if(!g || !g->w || !g->h) continue;
                float top=y+ascent-g->yoff*scale,bottom=top-g->h*scale;
                float l=x+g->xoff*scale,r=l+g->w*scale;
                float a=italic?(top-y)*0.20f:0,b=italic?(bottom-y)*0.20f:0;
                Vector3 quad[]={Vector3(l+b,bottom,0),Vector3(r+b,bottom,0),Vector3(r+a,top,0),Vector3(l+a,top,0)};
                float uv[]={g->u0,g->v1,g->u1,g->v1,g->u1,g->v0,g->u0,g->v0};
                mesh.polygon(quad,4,uv);
                if(bold) {for(int v=0;v<4;++v) quad[v].x+=size*0.035f;mesh.polygon(quad,4,uv);}
            }
        }
        if(trackCarets) {
            worldCache->carets.push_back(TextCaret(offset,(unsigned)i,x,y+ascent,-size));
            while(offset<text.size() && text[offset]=='\r') ++offset;
            if(offset<text.size() && text[offset]=='\n') ++offset;
        }
    }
    return mesh.finish(out,extruded?material:&worldCache->sprite);
}
Mesh* Text2D::Geometry(bool finalRender) {
    if(InCanvas()) return NULL;
    if(!worldCache) worldCache=new WorldTextCache;
    TextShapeSlot& slot=finalRender && solid && resolution!=renderResolution?worldCache->render:worldCache->preview;
    float steps=solid?(finalRender?renderResolution:resolution):0;
    if(!slot.matches(*this,steps)) {
        delete slot.mesh;slot.mesh=NULL;
        bool old=W3dRootCreating; W3dRootCreating=true;
        Mesh* m=new Mesh(NULL,Vector3()); W3dRootCreating=old;
        m->Parent=this;m->name=name;
        if(BuildTextMesh(m,&slot==&worldCache->render)) slot.mesh=m; else delete m;
        slot.record(*this,steps);
    }
    if(slot.mesh && !slot.mesh->materialsGroup.empty()) {
        slot.mesh->materialsGroup[0].material=solid?(material?material:MaterialDefault):&worldCache->sprite;
        if(!solid) memcpy(worldCache->sprite.diffuse,color,sizeof(color));
    }
    if(slot.mesh) {
        Mesh* m=slot.mesh;
        m->visible=visible; m->renderable=renderable; m->isStatic=isStatic;
        m->projectsShadow=projectsShadow; m->receivesShadow=receivesShadow; m->bouncesLight=bouncesLight;
        m->catchesShadows=catchesShadows; m->inProbes=inProbes; m->select=select;
    }
    return slot.mesh;
}
// Framing reads the current preview mesh, including edits made since the last draw.
static const Mesh* TextFocusGeometry(const Text2D& text) {
    const Mesh* mesh = const_cast<Text2D&>(text).Geometry(false);
    return mesh && mesh->aabbOk ? mesh : NULL;
}

Vector3 Text2D::PointFocus() const {
    const Mesh* mesh = TextFocusGeometry(*this);
    if (!mesh) return Object::PointFocus();
    return LocalToWorld((mesh->aabbMin + mesh->aabbMax) * 0.5f);
}

float Text2D::FocusRadius() const {
    const Mesh* mesh = TextFocusGeometry(*this);
    if (!mesh) return Object::FocusRadius();
    const Vector3 half = (mesh->aabbMax - mesh->aabbMin) * 0.5f;
    Matrix4 linear;
    GetWorldMatrix(linear);
    linear.m[12] = linear.m[13] = linear.m[14] = 0.0f;
    // Opposite corners are equally distant, even with rotated, non-uniformly scaled parents.
    float maxSquared = 0.0f;
    for (int i = 0; i < 4; ++i) {
        const Vector3 corner((i & 1) ? half.x : -half.x, (i & 2) ? half.y : -half.y, half.z);
        maxSquared = std::max(maxSquared, (linear * corner).LengthSq());
    }
    return sqrtf(maxSquared);
}

const std::vector<TextCaret>& WorldTextCarets(Text2D& text) {
    if(!text.worldCache) text.worldCache=new WorldTextCache;
    if(!text.worldCache->editing) {
        text.worldCache->editing=true;
        text.worldCache->preview.ready=false;
    }
    text.Geometry(false);
    static const std::vector<TextCaret> empty;
    return text.worldCache ? text.worldCache->carets : empty;
}
void ReleaseWorldTextCarets(Text2D& text) {
    if(!text.worldCache) return;
    text.worldCache->editing=false;
    std::vector<TextCaret>().swap(text.worldCache->carets);
}
void Text2D::RenderObject() {
    Mesh* m=Geometry(gfx::w3dRenderFinal && !gfx::w3dPassProbe);
    if(!m) return;
    // For a sprite the atlas defines the silhouette, including in the solid viewport.
    const bool wasSolid=w3dRenderSolid;
    if(!solid) w3dRenderSolid=false;
    m->RenderObject();
    w3dRenderSolid=wasSolid;
}
bool Text2D::SpritePixels(std::vector<unsigned char>& pixels,int& w,int& h) {
    std::string path=fontBitmap.empty()?source:fontBitmap;
    w3dui::W3dTextAtlas* a=Font2DGet(path);
    if(!a && !fontBitmap.empty()) {path=source; a=Font2DGet(path);}
    if(!a) return false;
    w=a->atlasW;h=a->atlasH;
    if(a->imagePath.empty()) {
        w3dui::W3dTextAtlas* tmp=BakeTTF(path,64,&pixels); if(!tmp) return false; delete tmp;
        for(size_t i=0;i<pixels.size();i+=4) pixels[i]=pixels[i+1]=pixels[i+2]=255;
        return true;
    }
    int iw,ih;unsigned char* rgba=NULL;
    if(!gfx::DecodeImage(a->imagePath.c_str(),&rgba,&iw,&ih) || !rgba) return false;
    if(iw>w || ih>h){gfx::FreeImage(rgba);return false;}
    pixels.assign((size_t)w*h*4,0);
    for(int y=0;y<ih;++y) memcpy(&pixels[(size_t)y*w*4],rgba+(size_t)y*iw*4,(size_t)iw*4);
    gfx::FreeImage(rgba);return true;
}
