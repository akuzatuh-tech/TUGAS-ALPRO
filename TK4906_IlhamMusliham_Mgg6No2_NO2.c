//Kelas : TK4906, Nama: Ilham Musliham, NIM: 101032500241, Kode : No1

#include <stdio.h>
#include <string.h>

struct DataNilai{
    int NIM;
    char MK[10];
    int nilai;
    char status[10];
    };
struct DataNilai data[10];

void BacaData(int N) {
    for (int i=0;i<N;i++) {
        printf("NIM : ");
        scanf("%d", &data[i].NIM);
        printf("MK : ");
        scanf("%s",data[i].MK);
        printf("Nilai: ");
        scanf("%d", &data[i].nilai);
    }
}

void IsiStatus(int N) {
    for (int i=0;i<N;i++) {
        if (data[i].nilai>=81&&data[i].nilai<=100)
            strcpy(data[i].status,"Hebat");
        else if (data[i].nilai >= 61 && data[i].nilai <= 80)
            strcpy(data[i].status,"Bagus");
        else if (data[i].nilai >= 41 && data[i].nilai <= 60)
            strcpy(data[i].status,"Cukup");
        else
            strcpy(data[i].status,"TakLulus");
    }
}

float HitungRata(int totalnilai,int cacahnilai) {
    return (float)totalnilai/cacahnilai;
}

int main() {
    int N;

    printf("Masukkan jumlah data (N): ");
    scanf("%d", &N);

    BacaData(N);
    IsiStatus(N);

    printf("\nNIM MK Nilai Status\n");
    for (int i=0;i<N;i++) {
        printf("%d %s %d %s\n",data[i].NIM,data[i].MK,data[i].nilai,data[i].status);
    }

    int nimCari;
    printf("\nMasukkan NIM yang ingin dihitung rata-ratanya: ");
    scanf("%d", &nimCari);

    int totalnilai =0, cacahnilai =0;
    for (int i=0;i<N;i++) {
        if (data[i].NIM==nimCari) {
            totalnilai +=data[i].nilai;
            cacahnilai++;
        }
    }
    printf("Data Nilai NIM: %d\n", nimCari);
    printf("Jumlah MK: %d Total Nilai:%d Nilai Rata-rata: %f\n",
           cacahnilai,totalnilai,HitungRata(totalnilai,cacahnilai));

    return 0;
}
