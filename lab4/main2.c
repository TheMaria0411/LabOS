#include <stdio.h>
#include <dlfcn.h>
#include "library.h"

static void *lib;
static sin_integral_func *sin_integral_f;
static e_func *e_f;

static int load(const char *path) {
    void *h = dlopen(path, RTLD_NOW | RTLD_LOCAL);
    if (!h) {
        fprintf(stderr, "dlopen failed: %s\n", dlerror());
        return 0;
    }
    
    dlerror(); 
    sin_integral_func *f1 = dlsym(h, "sin_integral");
    const char *err1 = dlerror();

    dlerror(); 
    e_func *f2 = dlsym(h, "e");
    const char *err2 = dlerror();

    if (err1 != NULL || err2 != NULL) {
        if (err1 != NULL) fprintf(stderr, "dlsym failed: %s\n", err1);
        else fprintf(stderr, "dlsym failed: %s\n", err2);
        dlclose(h);
        return 0;
    }

    if (lib) dlclose(lib);
    lib = h;
    sin_integral_f = f1;
    e_f = f2;
    return 1;
}

int main() {
    const char *libs[] = {"./lib1.so", "./lib2.so"};
    int cur = 0;
    if (!load(libs[1])) return 0;

    int func;
    printf("Enter 1 a b h  or  2 x  or  0\n");
    while (scanf("%d", &func) == 1) {
        if (func == 0) {
            cur = !cur;
            if (load(libs[cur])) printf("Library switch %s\n", libs[cur]);
        } else if (func == 1) {
            float a, b, h;
            if (scanf("%f %f %f", &a, &b, &h) != 3) {
                printf("Wrong args\n");
                continue;
            }
            printf("sin_integral = %f\n", sin_integral_f(a, b, h));
        }else if (func == 2) {
            int x;
            if (scanf("%d", &x) != 1) {
                printf("Wrong args\n");
                continue;
            }
            printf("e = %f\n", e_f(x));
        } else printf("Wrong function\n");
    }
    if (lib) dlclose(lib);
    return 0;
}
