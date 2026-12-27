"""Escreve teste.txt: volta pela cidade. Pontos em coordenadas do jogo. Uso: route.py <pasta> [altura] [metros por quadro]"""
import math, os, sys
PONTOS = [('algonquin-sul', -100, -700), ('algonquin-meio', -150, 300), ('parque', -100, 950), ('algonquin-norte', -150, 1600), ('bohan', 700, 1750), ('ilha-prisao', 560, 1000), ('dukes', 1300, 750), ('aeroporto', 2250, 450), ('dukes-sul', 1500, 150), ('broker', 1000, -200), ('praia', 1200, -800), ('ponte', 450, -350), ('estatua', -610, -800), ('alderney-sul', -1300, -550), ('alderney-meio', -1250, 500), ('alderney-norte', -1100, 1400)]
def main(d, alt=60., passo=1.):
    L = []; g = lambda x, y: (x + 150, 575 - y)
    for k, ((a, x0, y0), (b, x1, y1)) in enumerate(zip(PONTOS, PONTOS[1:])):
        p, q = g(x0, y0), g(x1, y1); dx, dz = q[0] - p[0], q[1] - p[1]; n = int(math.hypot(dx, dz) / passo); yaw = math.atan2(dx, dz); L.append(f'{b} 0 {n} 1 {p[0]} {alt} {p[1]} {yaw:.3f} -.3 {q[0]} {alt} {q[1]} {yaw:.3f} -.3')
    for b, x, y in PONTOS: x, z = g(x, y); L.append(f'noite-{b} 1 120 1 {x} {alt} {z} 3.1 -.3 {x + 20} {alt} {z} 3.4 -.3')
    open(os.path.join(d, 'teste.txt'), 'w', newline='\n').write('\n'.join(L) + '\n'); print(len(L), 'trechos')
if __name__ == '__main__': main(sys.argv[1], *map(float, sys.argv[2:]))
