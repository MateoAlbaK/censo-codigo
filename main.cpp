#include <string>
#include <iostream>
#include <fstream>
#include <cstdlib>

using namespace std;

struct Registro {
    int id;
    char nivel[30], departamento[50], provincia[50], municipio[100], area_edad[100];
    long total_2024, hombres_2024, mujeres_2024;
};

struct Indice { int id; long posicion; };

long parseNum(string s) {
    string t = "";
    for(int i=0; i<s.length(); i++) if(s[i]>='0' && s[i]<='9') t+=s[i];
    return t=="" ? 0 : atol(t.c_str());
}

void copyStr(char* dst, string src, int maxL) {
    int i=0;
    for(; i<maxL-1 && i<src.length(); i++) dst[i] = src[i];
    dst[i] = '\0';
}

void cargar() {
    ifstream csv("poblacion.csv");
    if(!csv) { cout<<"Error abriendo poblacion.csv\n"; return; }
    ofstream bin("datos.bin", ios::binary), cat("catalogo_ids.txt");
    
    string linea;
    for(int i=0; i<8; i++) getline(csv, linea);
    
    int c=0;
    string current_area = "";
    
    while(getline(csv, linea)) {
        if(linea=="") continue;
        string col[16]; int s=0;
        for(int i=0; i<16 && s<linea.length(); i++) {
            int e = linea.find(';', s);
            if(e==-1) e = linea.length();
            col[i] = linea.substr(s, e-s);
            s = e+1;
        }
        if(col[1]=="" || col[1][0]<'0' || col[1][0]>'9') continue;
        
        Registro r = {0};
        r.id = atoi(col[1].c_str());
        copyStr(r.nivel, col[2], 30); copyStr(r.departamento, col[3], 50);
        copyStr(r.provincia, col[4], 50); copyStr(r.municipio, col[5], 100);
        
        // Detectar si estamos en bloque Urbano o Rural
        string area_val = col[6];
        if (area_val == "Urbana" || area_val == "Rural") {
            current_area = area_val;
        } else if (area_val == col[5] || area_val == col[4] || area_val == col[3] || area_val == "Bolivia") {
            current_area = "Total";
        }
        
        // Concatenar el área si es un grupo de edad
        string area_final = area_val;
        if (area_val.find("0 a 14") != string::npos || 
            area_val.find("15 a 64") != string::npos || 
            area_val.find("65 o m") != string::npos) {
            if (current_area != "" && current_area != "Total") {
                area_final = current_area + " - " + area_val;
            }
        }
        
        copyStr(r.area_edad, area_final, 100);
        r.total_2024=parseNum(col[13]); r.hombres_2024=parseNum(col[14]); r.mujeres_2024=parseNum(col[15]);
        
        bin.write((char*)&r, sizeof(Registro));
        string u = "";
        if(r.departamento[0]) u += r.departamento;
        if(r.provincia[0]) u += " -> " + string(r.provincia);
        if(r.municipio[0]) u += " -> " + string(r.municipio);
        if(u == "") u = "Bolivia";
        cat<<r.id<<" | "<<r.nivel<<" | "<<u<<" ["<<r.area_edad<<"]\n";
        c++;
    }
    cout<<"Binario creado: "<<c<<" registros. Catalogo generado.\n";
}

Indice* crear_idx(int& n) {
    ifstream bin("datos.bin", ios::binary);
    if(!bin) { cout<<"Cargue el CSV primero (Opcion 1).\n"; return nullptr; }
    bin.seekg(0, ios::end); n = bin.tellg()/sizeof(Registro); bin.seekg(0, ios::beg);
    Indice* idx = new Indice[n];
    for(int i=0; i<n; i++) {
        long p = bin.tellg(); Registro r; bin.read((char*)&r, sizeof(Registro));
        idx[i].id=r.id; idx[i].posicion=p;
    }
    cout<<"Indice creado en memoria.\n"; return idx;
}

void buscar(Indice* idx, int n) {
    int id, izq=0, der=n-1; long pos=-1;
    cout<<"ID a buscar: "; cin>>id;
    while(izq<=der) {
        int m=izq+(der-izq)/2;
        if(idx[m].id==id){ pos=idx[m].posicion; break; }
        if(idx[m].id<id) izq=m+1; else der=m-1;
    }
    if(pos!=-1) {
        ifstream bin("datos.bin", ios::binary); bin.seekg(pos); Registro r; bin.read((char*)&r, sizeof(Registro));
        cout<<"\n--- REGISTRO ---\nID: "<<r.id<<"\nNivel: "<<r.nivel 
            <<"\nLugar: "<<r.departamento<<", "<<r.provincia<<", "<<r.municipio
            <<"\nArea: "<<r.area_edad<<"\nTotal: "<<r.total_2024<<" (H: "<<r.hombres_2024<<" M: "<<r.mujeres_2024<<")\n";
    } else cout<<"No encontrado.\n";
}

void m_sort(Registro* a, int l, int r_idx) {
    if(l>=r_idx) return;
    int m=l+(r_idx-l)/2;
    m_sort(a, l, m); m_sort(a, m+1, r_idx);
    
    int n1=m-l+1, n2=r_idx-m;
    Registro* L=new Registro[n1]; Registro* R=new Registro[n2];
    for(int i=0; i<n1; i++) L[i]=a[l+i];
    for(int i=0; i<n2; i++) R[i]=a[m+1+i];
    
    int i=0, j=0, k=l;
    while(i<n1 && j<n2) a[k++] = (L[i].total_2024 >= R[j].total_2024) ? L[i++] : R[j++];
    while(i<n1) a[k++] = L[i++];
    while(j<n2) a[k++] = R[j++];
    delete[] L; delete[] R;
}

void ordenar() {
    ifstream bin("datos.bin", ios::binary); if(!bin){ cout<<"Falta datos.bin\n"; return; }
    bin.seekg(0, ios::end); int n=bin.tellg()/sizeof(Registro); bin.seekg(0, ios::beg);
    Registro* a=new Registro[n]; bin.read((char*)a, n*sizeof(Registro)); bin.close();
    
    m_sort(a, 0, n-1);
    ofstream bout("datos_ordenados.bin", ios::binary); bout.write((char*)a, n*sizeof(Registro));
    
    cout<<"\n--- TOP 20 POBLACION ---\n";
    for(int i=0; i<20 && i<n; i++) cout<<i+1<<". ["<<a[i].nivel<<"] "<<(string(a[i].municipio)!=""?a[i].municipio:a[i].departamento)<<" - "<<a[i].area_edad<<": "<<a[i].total_2024<<"\n";
    delete[] a;
}

void reportes() {
    ifstream bin("datos.bin", ios::binary); if(!bin){ cout<<"Falta datos.bin\n"; return; }
    bin.seekg(0, ios::end); int n=bin.tellg()/sizeof(Registro); bin.seekg(0, ios::beg);
    Registro* a=new Registro[n]; bin.read((char*)a, n*sizeof(Registro));
    
    ofstream txt("reporte_sumatorias.txt");
    txt<<"--- REPORTE ---\n";
    for(int i=0; i<n; i++) {
        if(string(a[i].nivel)=="Departamento" && string(a[i].area_edad)==a[i].departamento) {
            txt<<"\nDEPTO: "<<a[i].departamento<<" | Total: "<<a[i].total_2024<<"\n";
            for(int j=0; j<n; j++) {
                if(string(a[j].nivel)=="Municipio/TIOC" && string(a[j].area_edad)==a[j].municipio && string(a[j].departamento)==a[i].departamento)
                    txt<<" * Mun "<<a[j].municipio<<": "<<a[j].total_2024<<"\n";
            }
        }
    }
    delete[] a; cout<<"Reporte generado en reporte_sumatorias.txt\n";
}

int main() {
    system("chcp 65001 > nul"); 
    Indice* idx = nullptr; int n_idx = 0; int op;
    do {
        system("cls");
        cout<<"\n------------ PROYECTO CENSO 2024 ----------------\n";
        cout<<"1. Cargar CSV\n2. Buscar por ID\n3. Ordenar y Top 20\n4. Reportes\n5. Salir\nOpcion: ";
        cin>>op;
        
        if(op==1) cargar();
        else if(op==2) { if(!idx) idx=crear_idx(n_idx); if(idx) buscar(idx, n_idx); }
        else if(op==3) ordenar();
        else if(op==4) reportes();
        
        if(op!=5) { cout<<"\n"; system("pause"); }
    } while(op!=5);
    
    delete[] idx; return 0;
}
