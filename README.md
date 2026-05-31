# Introducere

In prima parte a programului am realizat comenzile UNDO si REDO care au ca
scop sa gestioneze istoricul acțiunilor programului.

Comanda UNDO ia ultima actiune din stiva undo_stack si o muta in redo_stack.
Apoi in functie de tipul actiunii modifica starea curenta astfel incat sa se
ajunga la cea anterioara.

Comanda REDO ia ultima actiune din redo_stack si o muta in undo_stack si apoi reaplica
efectul comenzii undone, afisand mesajele corespunzatoare.

# Grafeme fractale

In a doua parte a programului au fost introduse doua comenzi: LSYSTEM si DERIVE.

Comanda LSYSTEM incarca un fisier cu extensia lsys si citeste numele lui,
axioma, numarul de reguli si regulile. In plus, salveaza starea inainte si dupa comanda pentru UNDO
si REDO.

Comanda DERIVE aplica regulile L-system asupra axiomei de un der_count numar de
ori (primit la tastatura) si construieste un sir nou la fiecare derivare. La
final afiseaza rezultatul.

# Turtle graphics

In a treia parte a programului am implementate 3 comenzi: LOAD, SAVE si TURTLE.

Comanda LOAD incarca o imagine de tip ppm si citeste headerul, dimensiunile si pixelii. In plus salveaza starea pentru UNDO si REDO.

Comanda SAVE salveaza imaginea finala intr-un fisier cu extensia ppm.

Comanda TURTLE citeste parametrii comenzii (pozitie, pas, unghi, culoare, numar
de derivari) si deriveaza L-systemul incarcat. Interpreteaza sirul rezultat: F
traseaza o linie folosind Algoritmul lui Bresenham pentru linii, +/- schimba
unghiul testoasei si [/] salveaza/recupereaza starea testoasei.

# Font

In a patra parte apar doua comenzi: FONT si TYPE.

Comanda FONT incarca un fisier cu extensie bdf si citeste numele fontului, 
numarul de glife si fiecare glifa in parte. In plus, salveaza starea pentru UNDO si REDO.

Comanda TYPE citeste textul dintre ghilimele, coordonatele si culoarea, si, 
pentru fiecare caracter, cauta glifa in font, parcurge bitmap-ul glifei si
deseneaza pixelii 1 in imagine. In plus, salveaza starea pentru UNDO si REDO.

# Gravura

In ultima parte a programului este implementata ultima comanda: BITCHECK.

Comanda BITCHECK parcurge toti bitii imaginii si ii grupeaza in cate 4 biti
consecutivi. In acestia cuta pattern-urile: 0010 si 1101. Daca gaseste unul,
considera bitul al treilea ca fiind suspect si calculeaza pixelul si canalul in
care se afla. Simuleaza un flip al acelui bit si afiseaza un mesaj de waning cu
pixelul afectat
