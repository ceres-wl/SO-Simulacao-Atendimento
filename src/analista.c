#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include <semaphore.h>
#include <errno.h>

// TODO decidir como vamos ler o pid do analista, podemos ler só no inicio do programa,
// mas daí tem obrigatoriamente que abrir o analista antes do atendimento

// TODO printar pid num arquivo quando iniciar

int esperar_sem(sem_t *sem){
    int r;
    do {
        r = sem_wait(sem);
    } while (r == -1 && errno == EINTR);

    return r;
}

int main(){
    sem_unlink("/sem_block");
    sem_unlink("/sem_acorda_analista");
    sem_unlink("/sem_analista_pronto");

    sem_t *sem_block = sem_open("/sem_block", O_CREAT | O_EXCL, 0644, 1);
    sem_t *sem_acorda = sem_open("/sem_acorda_analista", O_CREAT | O_EXCL, 0644, 0);
    sem_t *sem_pronto = sem_open("/sem_analista_pronto", O_CREAT | O_EXCL, 0644, 0);

    FILE* analista_f = fopen("pid_analista.txt", "w");
    fprintf(analista_f, "%d", getpid());
    fclose(analista_f);

    while (1){
        if(esperar_sem(sem_acorda) == -1) continue;
        
        if(esperar_sem(sem_block) == -1){
            perror("Erro ao bloquear LNG");
            sem_post(sem_pronto);
            continue;
        }

        FILE* lng = fopen("lng.txt", "r+");

        if (lng == NULL) {
            sem_post(sem_block);
            sem_post(sem_pronto);
            continue;
        }

        // PID no linux vai até 7 digitos acho, botei um extra pra garantir
        char str[10] = "";
        int i = 0;
        do{
            char* res = fgets(str, sizeof(str), lng);
            if(res == NULL) break;
            printf("%s", str);
            i++;
        }while(i < 10);

        long cur_pos = ftell(lng);
        fseek(lng, 0, SEEK_END);

        long size = ftell(lng) - cur_pos;
        char* remaining_content = malloc(size + 1);
        
        fseek(lng, cur_pos, SEEK_SET);
        size_t lidos = fread(remaining_content, 1, size, lng);
        remaining_content[lidos] = '\0';
        
        // Reescrevendo o resto dos PIDs que não lemos no lng
        // Eu poderia só reabrir o arquivo destruindo ele mas acho q é mais lento
        // ftruncate(lng->_fileno, 0);
        fclose(lng);
        lng = fopen("lng.txt", "w");
        
        fseek(lng, 0, 0);
        fprintf(lng, "%s", remaining_content);
        free(remaining_content);

        // Jogar os prints logo no terminal antes de continuar
        fflush(stdout);

        // Esse sleep era pra diminuir as chances do 
        // usleep(20);

        fclose(lng);
        fflush(stdout);

        sem_post(sem_block);
        sem_post(sem_pronto);
    }
}