/*
 * galaxia.c: desenha a capa deste perfil e escreve um arquivo SVG.
 *
 * Todas as estrelas já existem no primeiro quadro, divididas em anéis,
 * e cada anel começa girado e esticado ao acaso. A animação só leva cada anel de
 * volta ao lugar. Quando todos chegam, aparecem os braços da espiral logarítmica:
 *
 *     r = a * e^(b * theta)      isolando o ângulo:  theta = ln(r / a) / b
 *
 * Nenhuma estrela nasce ou some no caminho: a matéria só muda de lugar.
 *
 * Uso:  cc galaxia.c -o galaxia -lm && ./galaxia > galaxia.svg
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>

#include "titulo.h" /* NOME e FORMULA, em vetor */

#define PI       3.14159265358979323846
#define LARGURA  1280
#define ALTURA   400
#define ANEIS    48
#define RAIO_MAX 560.0
#define A        15.0 /* raio em que o braço começa */
#define B        0.30 /* abertura: quanto maior, mais solto o braço */

typedef struct { double r, g, b; } Cor;

/* Gerador próprio (xorshift) com semente fixa: a mesma imagem em qualquer máquina. */
static uint32_t semente = 2654435769u;

static double sorteio(void) /* de 0 a 1 */
{
    semente ^= semente << 13;
    semente ^= semente >> 17;
    semente ^= semente << 5;
    return semente / 4294967296.0;
}

static double desvio(void) /* de -1 a 1, com mais chance perto de 0 */
{
    return (sorteio() + sorteio() + sorteio()) / 1.5 - 1.0;
}

static double angulo_do_braco(double raio)
{
    return log(raio / A) / B;
}

/* Do dourado no centro ao azul-esverdeado na borda. t vai de 0 a 1. */
static Cor cor_do_anel(double t)
{
    static const Cor p[4] = {{255, 238, 200}, {240, 190, 100}, {150, 212, 196}, {70, 160, 170}};
    double x = t * 3.0;
    int i = x < 2.0 ? (int)x : 2;
    double f = x - i;
    Cor c = {p[i].r + (p[i + 1].r - p[i].r) * f,
             p[i].g + (p[i + 1].g - p[i].g) * f,
             p[i].b + (p[i + 1].b - p[i].b) * f};
    return c;
}

/* Cada estrela é um risco curtinho de ponta redonda, que ocupa poucos bytes.
 * O risco é vertical para compensar a inclinação: achatado, ele volta a parecer redondo. */
static void estrelas(int quantas, double tamanho, double dentro, double fora)
{
    printf("<path stroke-width=\"%.1f\" d=\"", tamanho);
    for (int i = 0; i < quantas; i++) {
        double raio = dentro + (fora - dentro) * sorteio();
        double theta;
        if (sorteio() < 0.80) /* 80% seguem um dos dois braços, os outros se espalham */
            theta = angulo_do_braco(raio) + PI * (i % 2) + 0.42 * desvio();
        else
            theta = 2.0 * PI * sorteio();
        printf("M%.1f %.1fv%.1f", raio * cos(theta), raio * sin(theta), 0.7 * tamanho);
    }
    puts("\"/>");
}

int main(void)
{
    printf("<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 %d %d\" role=\"img\">\n", LARGURA, ALTURA);
    puts("<title>Alexandre Ohiro</title>");
    puts("<desc>Estrelas espalhadas giram em anéis até formar uma galáxia em espiral logarítmica.</desc>");
    puts("<style>\n"
         ".anel{animation:girar 7s cubic-bezier(.2,.7,.15,1) both}\n"
         ".curva{stroke-dasharray:1;animation:tracar 2.6s 5.2s ease-in-out both}\n"
         ".formula{animation:surgir 1.2s 7.2s ease-out both}\n"
         "@keyframes girar{from{transform:rotate(var(--g)) scale(var(--e))}}\n"
         "@keyframes tracar{from{stroke-dashoffset:1}}\n"
         "@keyframes surgir{from{opacity:0}}\n"
         "@media (prefers-reduced-motion:reduce){.anel,.curva,.formula{animation:none}}\n"
         "</style>");
    puts("<defs>\n"
         "<clipPath id=\"moldura\"><rect width=\"1280\" height=\"400\" rx=\"14\"/></clipPath>\n"
         "<radialGradient id=\"nucleo\"><stop stop-color=\"#ffedc4\" stop-opacity=\".95\"/>"
         "<stop offset=\".12\" stop-color=\"#f3c36b\" stop-opacity=\".55\"/>"
         "<stop offset=\".4\" stop-color=\"#8a6a3a\" stop-opacity=\".16\"/>"
         "<stop offset=\"1\" stop-color=\"#0b1322\" stop-opacity=\"0\"/></radialGradient>\n"
         "</defs>");
    puts("<g clip-path=\"url(#moldura)\">\n<rect width=\"1280\" height=\"400\" fill=\"#090f1c\"/>");

    /* A galáxia é desenhada de frente; esta linha a coloca no lugar e a inclina. */
    puts("<g transform=\"translate(918 200) rotate(-14) scale(1 .54)\">");
    puts("<circle r=\"250\" fill=\"url(#nucleo)\"/>");
    puts("<g fill=\"none\" stroke-linecap=\"round\">");
    for (int k = 0; k < ANEIS; k++) {
        double t = (double)k / (ANEIS - 1);
        double dentro = 8.0 + (RAIO_MAX - 8.0) * pow((double)k / ANEIS, 1.25);
        double fora = 8.0 + (RAIO_MAX - 8.0) * pow((double)(k + 1) / ANEIS, 1.25);
        int giro = 140 + (int)(300.0 * sorteio());
        double escala = 0.6 + 1.1 * sorteio();
        Cor c = cor_do_anel(t);
        printf("<g class=\"anel\" style=\"--g:-%ddeg;--e:%.2f\" stroke=\"#%02x%02x%02x\">",
               giro, escala, (int)c.r, (int)c.g, (int)c.b);
        estrelas(18 + 2 * k, 2.2, dentro, fora);
        estrelas(6 + k / 2, 3.6, dentro, fora);
        estrelas(1 + k / 12, 5.2, dentro, fora);
        puts("</g>");
    }
    puts("</g>");

    /* A mesma equação, agora como linha contínua sobre um dos braços. */
    printf("<path class=\"curva\" pathLength=\"1\" fill=\"none\" stroke=\"#f3c36b\" stroke-width=\"1.6\" d=\"");
    for (int i = 0; i <= 200; i++) {
        double theta = angulo_do_braco(RAIO_MAX * 0.93) * i / 200.0;
        double raio = A * exp(B * theta);
        printf("%c%.1f %.1f", i ? 'L' : 'M', raio * cos(theta), raio * sin(theta));
    }
    puts("\"/>\n</g>");

    printf("<path fill=\"#f5ecd9\" d=\"%s\"/>\n", NOME);
    printf("<path class=\"formula\" fill=\"#f3c36b\" transform=\"translate(1134 364) scale(.86)\" d=\"%s\"/>\n", FORMULA);
    puts("</g>\n</svg>");
    return 0;
}
