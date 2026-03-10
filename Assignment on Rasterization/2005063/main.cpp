#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <stack>
#include <cmath>
#include <algorithm>
#include <iomanip>
#include <limits>
#include <sys/stat.h>
#include <sys/types.h>
#ifdef _WIN32
#include <direct.h>
#endif

using namespace std;

struct Mat {
    double m[4][4];
    Mat(double diag = 1) {
        for (int i=0;i<4;i++) for (int j=0;j<4;j++) m[i][j]=0;
        for (int i=0;i<4;i++) m[i][i]=diag;
    }
};

struct Vec {
    double x, y, z, w;
    Vec(double x=0, double y=0, double z=0, double w=1): x(x), y(y), z(z), w(w) {}
};

Vec operator*(const Mat& mat, const Vec& v) {
    double res[4] = {};
    double arr[4] = {v.x, v.y, v.z, v.w};
    for (int i=0;i<4;i++)
        for (int j=0;j<4;j++)
            res[i] += mat.m[i][j] * arr[j];
    return Vec(res[0], res[1], res[2], res[3]);
}

Mat operator*(const Mat& a, const Mat& b) {
    Mat r(0);
    for (int i=0;i<4;i++)
        for (int j=0;j<4;j++)
            for (int k=0;k<4;k++)
                r.m[i][j] += a.m[i][k] * b.m[k][j];
    return r;
}

Mat translation(double tx, double ty, double tz) {
    Mat m = Mat(1);
    m.m[0][3]=tx; m.m[1][3]=ty; m.m[2][3]=tz;
    return m;
}
Mat scaling(double sx, double sy, double sz) {
    Mat m = Mat(1);
    m.m[0][0]=sx; m.m[1][1]=sy; m.m[2][2]=sz;
    return m;
}
Mat rotation(double angle, double ax, double ay, double az) {
    double rad = angle * M_PI / 180.0;
    double c = cos(rad), s = sin(rad);
    double len = sqrt(ax*ax + ay*ay + az*az);
    if(len == 0) len = 1;
    ax/=len; ay/=len; az/=len;
    Mat m(1);
    m.m[0][0]=c+ax*ax*(1-c);      m.m[0][1]=ax*ay*(1-c)-az*s; m.m[0][2]=ax*az*(1-c)+ay*s;
    m.m[1][0]=ay*ax*(1-c)+az*s;   m.m[1][1]=c+ay*ay*(1-c);    m.m[1][2]=ay*az*(1-c)-ax*s;
    m.m[2][0]=az*ax*(1-c)-ay*s;   m.m[2][1]=az*ay*(1-c)+ax*s; m.m[2][2]=c+az*az*(1-c);
    return m;
}

struct Triangle {
    Vec pts[3];
    Triangle(const Vec& a, const Vec& b, const Vec& c) { pts[0]=a; pts[1]=b; pts[2]=c; }
};

bool make_output_dir(const string& dirname) {
#ifdef _WIN32
    return _mkdir(dirname.c_str()) == 0 || errno == EEXIST;
#else
    return mkdir(dirname.c_str(), 0777) == 0 || errno == EEXIST;
#endif
}

struct RGB {
    unsigned char r, g, b;
    RGB(unsigned char r=0, unsigned char g=0, unsigned char b=0): r(r), g(g), b(b) {}
};

void writeBMP(const string& filename, int width, int height, const std::vector<RGB>& data) {
    ofstream fout(filename, ios::binary);

    int padSize = (4 - (width * 3) % 4) % 4;
    int filesize = 54 + (3 * width + padSize) * height;

    unsigned char bmpfileheader[14] = {
        'B','M',
        (unsigned char)(filesize), (unsigned char)(filesize >> 8), (unsigned char)(filesize >> 16), (unsigned char)(filesize >> 24),
        0,0, 0,0, 54,0,0,0
    };
    unsigned char bmpinfoheader[40] = {
        40,0,0,0,
        (unsigned char)(width), (unsigned char)(width >> 8), (unsigned char)(width >> 16), (unsigned char)(width >> 24),
        (unsigned char)(height), (unsigned char)(height >> 8), (unsigned char)(height >> 16), (unsigned char)(height >> 24),
        1,0,24,0
    };
    fout.write((char*)bmpfileheader, 14);
    fout.write((char*)bmpinfoheader, 40);

    unsigned char pad[3] = {0,0,0};
    for (int i = height-1; i >=0; --i) {
        for (int j = 0; j < width; ++j) {
            RGB pix = data[i*width+j];
            unsigned char color[3] = {pix.b, pix.g, pix.r};
            fout.write((char*)color, 3);
        }
        fout.write((char*)pad, padSize);
    }
    fout.close();
}

void parse_scene(const string& filename, vector<Triangle>& tris, vector<Mat>& model_mats,
                 Vec& eye, Vec& look, Vec& up, double& fovY, double& aspect, double& near, double& far) {
    ifstream fin(filename);
    string line, cmd;
    stack<Mat> stk;
    stk.push(Mat(1));

    // Camera
    for(int i=0;i<4;i++) {
        getline(fin, line);
        stringstream ss(line);
        if(i==0) ss >> eye.x >> eye.y >> eye.z;
        if(i==1) ss >> look.x >> look.y >> look.z;
        if(i==2) ss >> up.x >> up.y >> up.z;
        if(i==3) ss >> fovY >> aspect >> near >> far;
    }

    while(getline(fin, line)) {
        if(line.empty()) continue;
        stringstream ss(line);
        ss >> cmd;
        if(cmd == "triangle") {
            Vec v[3];
            for(int i=0;i<3;i++) {
                getline(fin, line);
                stringstream pts(line);
                pts >> v[i].x >> v[i].y >> v[i].z; v[i].w = 1;
            }
            tris.push_back(Triangle(v[0], v[1], v[2]));
            model_mats.push_back(stk.top());
        } else if(cmd == "translate") {
            getline(fin, line);
            stringstream argss(line);
            double tx, ty, tz; argss >> tx >> ty >> tz;
            stk.top() = stk.top() * translation(tx, ty, tz);
        } else if(cmd == "scale") {
            getline(fin, line);
            stringstream argss(line);
            double sx, sy, sz; argss >> sx >> sy >> sz;
            stk.top() = stk.top() * scaling(sx, sy, sz);
        } else if(cmd == "rotate") {
            getline(fin, line);
            stringstream argss(line);
            double angle, ax, ay, az; argss >> angle >> ax >> ay >> az;
            stk.top() = stk.top() * rotation(angle, ax, ay, az);
        } else if(cmd == "push") {
            stk.push(stk.top());
        } else if(cmd == "pop") {
            if(stk.size()>1) stk.pop();
        } else if(cmd == "end") break;
    }
}

Mat lookAt(Vec eye, Vec look, Vec up) {
    Vec l = Vec(look.x-eye.x, look.y-eye.y, look.z-eye.z, 0);
    double l_len = sqrt(l.x*l.x + l.y*l.y + l.z*l.z);
    l.x/=l_len; l.y/=l_len; l.z/=l_len;
    double r_x = l.y*up.z - l.z*up.y;
    double r_y = l.z*up.x - l.x*up.z;
    double r_z = l.x*up.y - l.y*up.x;
    double r_len = sqrt(r_x*r_x + r_y*r_y + r_z*r_z);
    r_x/=r_len; r_y/=r_len; r_z/=r_len;
    double u_x = r_y*l.z - r_z*l.y;
    double u_y = r_z*l.x - r_x*l.z;
    double u_z = r_x*l.y - r_y*l.x;
    Mat mat(1);
    mat.m[0][0]=r_x; mat.m[0][1]=r_y; mat.m[0][2]=r_z; mat.m[0][3]=-r_x*eye.x-r_y*eye.y-r_z*eye.z;
    mat.m[1][0]=u_x; mat.m[1][1]=u_y; mat.m[1][2]=u_z; mat.m[1][3]=-u_x*eye.x-u_y*eye.y-u_z*eye.z;
    mat.m[2][0]=-l.x;mat.m[2][1]=-l.y;mat.m[2][2]=-l.z;mat.m[2][3]=l.x*eye.x+l.y*eye.y+l.z*eye.z;
    return mat;
}

Mat perspective(double fovY, double aspect, double near, double far) {
    double f = 1.0 / tan(fovY * M_PI / 360.0);
    Mat mat(0);
    mat.m[0][0] = f/aspect;
    mat.m[1][1] = f;
    mat.m[2][2] = (far+near)/(near-far);
    mat.m[2][3] = (2*far*near)/(near-far);
    mat.m[3][2] = -1;
    return mat;
}

void write_stage(const string& filename, const vector<Triangle>& tris) {
    ofstream fout(filename);
    for(auto& tri: tris) {
        for(int i=0;i<3;i++)
            fout << fixed << setprecision(7) << tri.pts[i].x << " " << tri.pts[i].y << " " << tri.pts[i].z << endl;
        fout << endl;
    }
    fout.close();
}

bool clipPoint(double x, double y, double z, 
               double xLeft, double xRight, 
               double yBottom, double yTop, 
               double zFront, double zRear) {
    return (x >= xLeft && x <= xRight && 
            y >= yBottom && y <= yTop && 
            z >= zFront && z <= zRear);
}

// Clip a triangle against the view volume and return the clipped triangles
vector<Triangle> clipTriangle(const Triangle& tri, 
                             double xLeft, double xRight, 
                             double yBottom, double yTop, 
                             double zFront, double zRear) {
    vector<Triangle> clipped;
    vector<Vec> insidePoints;

    for (int i = 0; i < 3; i++) {
        if (clipPoint(tri.pts[i].x, tri.pts[i].y, tri.pts[i].z, 
                     xLeft, xRight, yBottom, yTop, zFront, zRear)) {
            insidePoints.push_back(tri.pts[i]);
        }
    }

    if (insidePoints.size() == 3) {
        clipped.push_back(tri);
        return clipped;
    }

    if (insidePoints.size() >= 1) {
        clipped.push_back(tri);
    }

    return clipped;
}

void rasterize(const vector<Triangle>& tris, int width, int height, vector<RGB>& image, 
              vector<vector<double>>& zBuffer, vector<vector<double>>& zBuf,
              double xLeft, double xRight, double yBottom, double yTop, 
              double zFront, double zRear) 
{
    image.resize(width*height, RGB(0,0,0));
    zBuffer.assign(height, vector<double>(width, std::numeric_limits<double>::infinity()));
    zBuf.assign(height, vector<double>(width, std::numeric_limits<double>::infinity()));

    for (size_t t=0; t<tris.size(); ++t) {
        static const RGB palette[] = {
            RGB(255,  0,255), RGB(  0,255,  0), RGB(255,255,  0),
            RGB(255,192,203), RGB(  0,255,255), RGB(128,  0,255),
            RGB(255,128,  0), RGB(  0,128,128), RGB(255, 64, 64),
            RGB(128,255,128), RGB(  0,  0,255), RGB(255,  0,  0)
        };
        RGB color = palette[t % (sizeof(palette)/sizeof(palette[0]))];

        vector<Triangle> clipped = clipTriangle(tris[t], xLeft, xRight, yBottom, yTop, zFront, zRear);
        
        for (const Triangle& tri : clipped) {
            struct P2 { double x, y, z; };
            P2 pts[3];
            double minx=1e9, miny=1e9, maxx=-1e9, maxy=-1e9;
            
            for (int i=0;i<3;i++) {
                double ndc_x = tri.pts[i].x;
                double ndc_y = tri.pts[i].y;
                double ndc_z = tri.pts[i].z;
                
                double px = (ndc_x - xLeft) / (xRight - xLeft) * (width-1);
                double py = (yTop - ndc_y) / (yTop - yBottom) * (height-1);
                pts[i] = {px, py, ndc_z};
                minx = min(minx, px); miny = min(miny, py);
                maxx = max(maxx, px); maxy = max(maxy, py);
            }

            int x0 = max(0, (int)floor(minx));
            int x1 = min(width-1, (int)ceil(maxx));
            int y0 = max(0, (int)floor(miny));
            int y1 = min(height-1, (int)ceil(maxy));

            for (int y = y0; y <= y1; ++y) {
                for (int x = x0; x <= x1; ++x) {
                    double px = x + 0.5, py = y + 0.5;
                    double den = (pts[1].y - pts[2].y)*(pts[0].x - pts[2].x) + (pts[2].x - pts[1].x)*(pts[0].y - pts[2].y);
                    if (fabs(den) < 1e-8) continue;
                    double alpha = ((pts[1].y - pts[2].y)*(px - pts[2].x) + (pts[2].x - pts[1].x)*(py - pts[2].y)) / den;
                    double beta  = ((pts[2].y - pts[0].y)*(px - pts[2].x) + (pts[0].x - pts[2].x)*(py - pts[2].y)) / den;
                    double gamma = 1 - alpha - beta;
                    if (alpha < -1e-7 || beta < -1e-7 || gamma < -1e-7) continue;

                    double z_ndc = alpha*pts[0].z + beta*pts[1].z + gamma*pts[2].z;
                    
                    if (z_ndc >= zFront && z_ndc <= zRear) {
                        if (z_ndc < zBuf[y][x] - 1e-9) {   
                            zBuf[y][x] = z_ndc;
                        }

                        double z_view = ((z_ndc + 1.0) * 0.5); 
                        if (z_view < zBuffer[y][x] - 1e-9) {    
                            zBuffer[y][x] = z_view;
                            image[y*width+x] = color;
                        }
                    }
                }
            }
        }
    }
}

int main() {
    string output_dir = "output";
    if (!make_output_dir(output_dir)) {
        cerr << "Could not create/find output directory '" << output_dir << "'\n";
        return 1;
    }

    int width, height;
    double xLeft, yBottom, zFront, zRear;
    ifstream fconf("config.txt");
    if (!fconf) { cerr << "Could not open config.txt\n"; return 1; }
    fconf >> width >> height >> xLeft >> yBottom >> zFront >> zRear;
    fconf.close();

    double xRight = -xLeft;
    double yTop = -yBottom;
    double zMax = zRear;

    vector<Triangle> tris;
    vector<Mat> model_mats;
    Vec eye, look, up;
    double fovY, aspect, near, far;
    parse_scene("scene.txt", tris, model_mats, eye, look, up, fovY, aspect, near, far);

    vector<Triangle> stage1;
    for (size_t i=0; i<tris.size(); ++i) {
        Triangle t = tris[i];
        for (int j=0;j<3;j++) {
            Vec p = model_mats[i] * t.pts[j];
            if (fabs(p.w) > 1e-8) {
                p.x /= p.w; p.y /= p.w; p.z /= p.w; p.w = 1;
            }
            t.pts[j] = p;
        }
        stage1.push_back(t);
    }
    write_stage(output_dir + "/stage1.txt", stage1);

    Mat view = lookAt(eye, look, up);
    vector<Triangle> stage2 = stage1;
    for (auto& tri : stage2)
        for (int j=0;j<3;j++) {
            Vec p = view * tri.pts[j];
            if (fabs(p.w) > 1e-8) {
                p.x /= p.w; p.y /= p.w; p.z /= p.w; p.w = 1;
            }
            tri.pts[j] = p;
        }
    write_stage(output_dir + "/stage2.txt", stage2);

    Mat proj = perspective(fovY, aspect, near, far);
    vector<Triangle> stage3 = stage2;
    for (auto& tri : stage3)
        for (int j=0;j<3;j++) {
            Vec p = proj * tri.pts[j];
            if (fabs(p.w) > 1e-8) {
                p.x /= p.w; p.y /= p.w; p.z /= p.w; p.w = 1;
            }
            tri.pts[j] = p;
        }
    write_stage(output_dir + "/stage3.txt", stage3);

    vector<RGB> image;
    vector<vector<double>> zBuffer;
    vector<vector<double>> zBuf;
    rasterize(stage3, width, height, image, zBuffer, zBuf, xLeft, xRight, yBottom, yTop, zFront, zRear);

    ofstream foutzb(output_dir + "/z_buffer.txt");
    foutzb << setprecision(6) << fixed;
    for (int y=0; y<height; ++y) {
        for (int x=0; x<width; ++x) {
            if (zBuf[y][x] < std::numeric_limits<double>::infinity() && zBuf[y][x] < zMax)
                foutzb << zBuf[y][x] << "\t";
            else
                foutzb << "\t";
        }
        foutzb << "\n";
    }
    foutzb.close();

    writeBMP(output_dir + "/out.bmp", width, height, image);

    cout << "All outputs written to '" << output_dir << "' folder!" << endl;
    return 0;
}