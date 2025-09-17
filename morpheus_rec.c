#define _XOPEN_SOURCE 700
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>
#include <unistd.h>

static int mkdir_p(const char *path, mode_t mode) {
    char tmp[1024];
    char *p = NULL;
    size_t len;

    if (!path) return -1;
    snprintf(tmp, sizeof(tmp), "%s", path);
    len = strlen(tmp);
    if (len == 0) return -1;
    if (tmp[len - 1] == '/') tmp[len - 1] = '\0';

    for (p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            if (mkdir(tmp, mode) != 0 && errno != EEXIST) return -1;
            *p = '/';
        }
    }
    if (mkdir(tmp, mode) != 0 && errno != EEXIST) return -1;
    return 0;
}

int main(int argc, char *argv[]) {
    // Configurações padrão
    const char *out_dir = "/home/follador/Videos/morpheus";
    const char *video_dev = "/dev/video0";        // ajuste se necessário
    const char *audio_in  = "default";            // entrada ALSA padrão; remova se não quiser áudio
    int width  = 1280;
    int height = 720;
    int fps    = 30;
    int duration_seconds = 0;                     // 0 = sem limite (até Ctrl+C)

    // Leitura de argumentos opcionais
    // Uso: ./morpheus_rec [duracao_em_segundos] [LARGURAxALTURA] [fps]
    if (argc >= 2) duration_seconds = atoi(argv[1]);
    if (argc >= 3) {
        if (sscanf(argv[2], "%dx%d", &width, &height) != 2) {
            fprintf(stderr, "Resolução inválida. Use formato LARGURAxALTURA (ex: 1920x1080)\n");
            return 1;
        }
    }
    if (argc >= 4) fps = atoi(argv[3]);

    // Garante diretório
    if (mkdir_p(out_dir, 0755) != 0) {
        perror("Falha ao criar diretório de saída");
        return 1;
    }

    // Monta timestamp para o nome do arquivo
    time_t now = time(NULL);
    struct tm tm_now;
    localtime_r(&now, &tm_now);

    char timestamp[64];
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d_%H-%M-%S", &tm_now);

    char outfile[2048];
    snprintf(outfile, sizeof(outfile), "%s/%s.mp4", out_dir, timestamp);

    // Monta comando ffmpeg
    // Vídeo: V4L2 do /dev/video0, H.264 (libx264); Áudio: ALSA 'default' (AAC)
    // Dica: se não quiser áudio, remova as partes marcadas com "AUDIO".
    char cmd[4096];
    if (duration_seconds > 0) {
        snprintf(
            cmd, sizeof(cmd),
            "ffmpeg -y "
            "-f v4l2 -framerate %d -video_size %dx%d -i %s "   // vídeo
            "-f alsa -i %s "                                    // AUDIO
            "-c:v libx264 -preset veryfast -crf 23 "
            "-c:a aac -b:a 128k "                               // AUDIO
            "-t %d "
            "\"%s\"",
            fps, width, height, video_dev,
            audio_in,
            duration_seconds,
            outfile
        );
    } else {
        snprintf(
            cmd, sizeof(cmd),
            "ffmpeg -y "
            "-f v4l2 -framerate %d -video_size %dx%d -i %s "
            "-f alsa -i %s "                                    // AUDIO
            "-c:v libx264 -preset veryfast -crf 23 "
            "-c:a aac -b:a 128k "                               // AUDIO
            "\"%s\"",
            fps, width, height, video_dev,
            audio_in,
            outfile
        );
    }

    printf("Gravando em: %s\n", outfile);
    printf("Comando: %s\n", cmd);

    // Executa o ffmpeg
    int ret = system(cmd);
    if (ret == -1) {
        perror("Falha ao executar ffmpeg");
        return 1;
    } else if (WEXITSTATUS(ret) != 0) {
        fprintf(stderr, "ffmpeg retornou código %d\n", WEXITSTATUS(ret));
        return WEXITSTATUS(ret);
    }

    printf("Concluído.\n");
    return 0;
}

