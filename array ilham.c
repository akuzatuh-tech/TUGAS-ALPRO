//Kelas : TK4906, Nama: Ilham Musliham, NIM: 101032500241, Kode : No1

#include <stdio.h>
#include <stdio.h>
int ArrNilai[] ={20,10,5,10,100,50,75,10,90,10};

void Tampil(int N) {
    printf("Isi array : ");
    for (int i=0;i<N;i++) {
        printf("%d, ",ArrNilai[i]);
    }
    printf("\n");
}
int LebihDari(int N,int Datamax) {
    int cacah = 0;
    for (int i=0;i<N;i++) {
        if (ArrNilai[i] > Datamax) {
            cacah++;
        }
    }
    return cacah;
}
int Cacah10(int N) {
    int cacah = 0;
    for (int i=0;i<N;i++) {
        if (ArrNilai[i]==10) {
            cacah++;
        }
    }
    return cacah;
}

float HitungRata(int N) {
    int total = 0;
    for (int i=0;i<N;i++) {
        total += ArrNilai[i];
    }
    return (float)total / N;
}

int main() {
    int N;

    printf("Program Operasi Array\n");
    printf("Masukkan jumlah elemen N (maks 10): ");
    scanf("%d", &N);
    printf("\n");

    Tampil(N);
    printf("\n");

    printf("Jumlah elemen > 25 : %d\n", LebihDari(N, 25));
    printf("Jumlah elemen = 10 : %d\n", Cacah10(N));
    printf("Nilai rata-rata    : %.2f\n", HitungRata(N));
    printf("===========================\n");

    return 0;
}
