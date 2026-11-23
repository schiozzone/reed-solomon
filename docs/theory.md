# Decodificador Reed-Solomon acortado sobre GF(256)

## 1. Planteo

Símbolos de 8 bits, $m = 8$ y $q = 2^m = 256$. El cuerpo $GF(256)$ es la extensión de $GF(2)$ por el polinomio primitivo

$$P(x) = x^8 + x^4 + x^3 + x^2 + 1$$

Su raíz $\alpha$ es primitiva, genera los 255 elementos no nulos, y $`\{1, \alpha, \dots, \alpha^7\}`$ es una base. Con las tablas `gflog` ($\log_\alpha x$) y `gfalog` ($\alpha^x$) un producto es una suma de exponentes módulo 255.

El código es un Reed-Solomon acortado $[n, k, n-k+1]$ con $n$ y $r = n - k$ variables. Con $r$ símbolos de control queda $[n, n-r, r+1]$, o sea $d = r + 1$, la cota de Singleton con igualdad (MDS).

El generador tiene $r$ raíces consecutivas desde $\alpha^b$, con $b = 1$:

$$g(x) = \sum_{j=0}^{r} g_j x^j = (x - \alpha^b)(x - \alpha^{b+1}) \cdots (x - \alpha^{b+r-1})$$

Las coordenadas se numeran desde 1 y los exponentes desde 0:

$$c = [c_1\ c_2\ \cdots\ c_n], \qquad c(x) = \sum_{i=0}^{n-1} c_{i+1} x^i$$

La posición $i$ tiene localizador $\alpha_i = \alpha^{i-1}$, así que $\alpha_k^{-1} = \alpha^{1-k}$ para $1 \le i \le n$.

## 2. Código acortado

Un código de longitud $n$ es el de longitud 255 con $255 - n$ símbolos de información fijos en cero, que no se transmiten:

$$\overbrace{\ \underbrace{\quad k \quad}_{\text{mensaje}}\ \big|\ \underbrace{\ 0 \cdots 0\ }_{255-n}\ \big|\ \underbrace{\ n-k\ }_{\text{control}}\ }^{255}$$

El programa:

- Procesa la entrada y fija $n$, $r$ y los archivos.
- Por cada bloque lo lee, lo decodifica y escribe el mensaje.
- Decodificar es calcular el síndrome, aplicar Euclides y calcular los errores.

## 3. Síndrome y ecuación clave

Los síndromes son la palabra recibida evaluada en las raíces de $g$, $S_l = y(\alpha^{b+l})$ para $0 \le l < r$. Al evaluar aparece la regla de exponentes

$$\alpha^{b(j-1)} \cdot \alpha^{(j-1)l} = \alpha^{(j-1)(b+l)}$$

Con $y = c + e$ sólo queda el error, $J$ es el conjunto de posiciones con error y $v_j = \alpha_j^b$ ($= \alpha_j$ con $b=1$):

$$S(x) = \sum_{l=0}^{r-1} S_l x^l \equiv \sum_{j \in J} \frac{e_j v_j}{1 - \alpha_j x} \pmod{x^r}$$

El localizador y el evaluador son

```math
\Lambda(x) = \prod_{j \in J} (1 - \alpha_j x), \qquad \Gamma(x) = \sum_{j \in J} e_j v_j \prod_{m \in J - \{j\}} (1 - \alpha_m x)
```

y cumplen la ecuación clave $\Lambda(x) S(x) \equiv \Gamma(x) \pmod{x^r}$, con $\deg \Gamma < \deg \Lambda \le r/2$.

## 4. Euclides

Se aplica Euclides extendido sobre $r_{-1} = x^r$ y $r_0 = S(x)$. Cada paso cumple $t_i S \equiv r_i \pmod{x^r}$. Se para en el primer $h$ con

$$\deg r_h < \frac{r}{2} \le \deg r_{h-1}$$

y entonces $`\Lambda = c\, t_h`$ y $`\Gamma = c\, r_h`$, donde $\Lambda(0) = 1$ fija $c = t_h(0)^{-1}$.

### Grados del primer paso

Sea $q = x^r \mathbin{\mathrm{div}} S(x)$, con $\deg S < r$, de modo que $q S + r_1 = x^r$ y $\deg(q S) = r$. Si $r/2 \le \deg S < r$,

$$0 < \deg q = r - \deg S \le \frac{r}{2} \le \deg S$$

y el resto $r_1 = x^r - q S$ tiene grado menor que $\deg S$.

### Producto y división

Para el producto $q S$ cada coeficiente es una diagonal de la tabla de productos, $(qS)_i = \sum_j q_j S_{i-j}$. Por ejemplo con $r = 5$, $q = a_0 + a_1 x + a_2 x^2$ y $S = \beta_0 + \beta_1 x + \beta_2 x^2 + \beta_3 x^3$:

```math
\begin{array}{c|ccc} & a_0 & a_1 & a_2 \\ \hline \beta_0 & 00 & 01 & 02 \\ \beta_1 & 10 & 11 & 12 \\ \beta_2 & 20 & 21 & 22 \\ \beta_3 & 30 & 31 & 32 \end{array}
```

Las celdas con igual suma de índices forman un coeficiente, de $x^0$ a $x^5$.

En la división $a \mathbin{\mathrm{div}} b$ con $\deg a > \deg b$, cada paso anula el término de mayor grado. Para $a_5 x^5 + \dots + a_0$ entre $\beta_3 x^3 + \dots + \beta_0$, el primer término del cociente es $\gamma x^2$ con

$$a_5 + \gamma \beta_3 = 0 \quad \Rightarrow \quad \gamma = \frac{-a_5}{\beta_3}$$

## 5. Chien y Forney

Las raíces de $\Lambda$ son los inversos de los localizadores de error:

$$\Lambda(\alpha_k^{-1}) = 0 \iff k \in J$$

Al evaluar $\Gamma$ en $\alpha_k^{-1}$ sólo sobrevive el término $j = k$. Al derivar $\Lambda$ y evaluar en la misma raíz sobrevive un solo término, con el mismo producto $`\Pi = \prod_{m \in J - \{k\}} (1 - \alpha_m \alpha_k^{-1})`$:

```math
\Lambda'(\alpha_k^{-1}) = -\alpha_k\, \Pi, \qquad \Gamma(\alpha_k^{-1}) = e_k v_k\, \Pi
```

```math
e_k = \frac{\Gamma(\alpha_k^{-1})}{v_k\, \Pi} = \frac{-\alpha_k}{v_k}\, \frac{\Gamma(\alpha_k^{-1})}{\Lambda'(\alpha_k^{-1})} = -\frac{\Gamma(\alpha_k^{-1})}{\Lambda'(\alpha_k^{-1})}
```

En característica 2 el signo no cuenta.

## 6. Un caso numérico

Los elementos se escriben como enteros, los bits son los coeficientes en la base $`\{1, \alpha, \dots, \alpha^7\}`$. Con $r = 10$ y $S(x) = 104x^9 + 188x^8 + 156x^7 + \cdots$, la primera división de $x^{10}$ entre $S(x)$ da

```math
x^{10} = (82x + 129)\, S(x) + 85
```

El primer término es $1/104 = 82$, y $82 \cdot 104 x^{10}$ deja $86x^9 + 196x^8 + \cdots$ en el resto. El resto 85 ya tiene grado menor que $r/2 = 5$, así que Euclides para con $t_1 = 82x + 129$ y $r_1 = 85$.

Normalizando con $c = 1/129 = 84$:

```math
\Lambda(x) = 84\,(82x + 129) = 37x + 1, \qquad \Gamma(x) = 84 \cdot 85 = 148
```

La raíz es $x = 1/37 = 86$. Como $37 = \alpha^{36}$, su inverso es $86 = \alpha^{219} = \alpha^{-36}$, luego $\alpha_k = \alpha^{36}$ y el error está en $k = 37$. Su valor, con $\Lambda' = 37$, es

$$e_{37} = \frac{\Gamma(86)}{\Lambda'(86)} = \frac{148}{37} = \frac{\alpha^{38}}{\alpha^{36}} = \alpha^2 = 4$$

Otro bloque da $\Lambda(x) = 53x + 1$, con raíz $1/53 = 195$. Como $53 = \alpha^{39}$ (`0x35`, $\alpha^5 + \alpha^4 + \alpha^2 + 1$), el error está en $k = 40$.

Si la posición 37 llega marcada como borradura, $M(x) = 1 + 37x$ ya la localiza. No queda error por localizar, $\tilde\Lambda = 1$, y el evaluador sale directo del síndrome modificado.

## 7. Errores y borraduras

Las borraduras son las posiciones conocidas $K$, con $\rho = |K|$, y su localizador está dado:

$$M(x) = \prod_{j \in K} (1 - \alpha_j x)$$

$S(x)$ y $\Lambda(x)$ quedan como antes, $\Lambda$ localiza sólo los errores $J$. El evaluador suma ahora sobre $J \cup K$:

```math
\Gamma(x) = \sum_{j \in J \cup K} e_j v_j \prod_{m \in (J \cup K) - \{j\}} (1 - \alpha_m x)
```

El síndrome modificado es

```math
\tilde S(x) = S(x)\, M(x) \pmod{x^r} \equiv M(x) \sum_{j \in J \cup K} \frac{e_j v_j}{1 - \alpha_j x}
```

y como $M(0) = 1$ es invertible módulo $x^r$, $\tilde S = 0 \iff S = 0 \iff e = 0$. La ecuación clave conserva su forma:

```math
\Lambda(x)\, \tilde S(x) \equiv \Gamma(x) \pmod{x^r}
```

### Construcción de $M$ y de $\tilde S$

$M$ se arma factor a factor. Multiplicar $m$ por $1 - \alpha_j x$ es restarle $`\alpha_j x\, m`$, que desplaza los coeficientes un lugar:

```math
m \leftarrow m - \alpha_j x\, m, \qquad \alpha_j x\,(m_0 + m_1 x + m_2 x^2) = m_0 \alpha_j x + m_1 \alpha_j x^2 + m_2 \alpha_j x^3
```

El coeficiente $i$ de $\tilde S$ suma $M_{i-j} S_j$ con $0 \le i - j \le \deg M$, o sea $i - \deg M \le j \le i$. Módulo $x^r$ sólo cuentan los $i < r$, la parte triangular de la tabla de productos.

### Grados y corte de Euclides

Ahora $\Gamma$ puede llegar a grado $\rho + \deg \Lambda - 1$:

$$\deg \Gamma < \rho + \deg \Lambda \le \frac{1}{2}(r + \rho)$$

Con $\tau = \deg \Lambda$ errores la condición de decodificación es $\rho + 2\tau \le r = d - 1$. Euclides sobre $x^r$ y $\tilde S$ da $`\Lambda = c\, t_h`$ y $`\Gamma = c\, r_h`$ con el corte

$$\deg r_h < \frac{1}{2}(r + \rho) \le \deg r_{h-1}$$

en lugar de $\deg r_h < r/2 \le \deg r_{h-1}$.

### Forney con borraduras

El producto sobre $J \cup K$ se separa en errores y borraduras:

```math
\prod_{m \in (J \cup K) - \{j\}} (1 - \alpha_m x) = \prod_{m \in J - \{j\}} (1 - \alpha_m x) \cdot \prod_{m \in K - \{j\}} (1 - \alpha_m x)
```

Para $e \in J \cup K$, cada término de $\Gamma(\alpha_e^{-1})$ con $j \ne e$ contiene el factor $1 - \alpha_e \alpha_e^{-1} = 0$:

```math
\Gamma(\alpha_e^{-1}) = e_e v_e \prod_{m \in (J \cup K) - \{e\}} (1 - \alpha_m \alpha_e^{-1})
```

La derivada de $\Lambda M$ en una de sus raíces deja el mismo producto:

```math
(\Lambda M)'(\alpha_k^{-1}) = -\alpha_k \prod_{m \in (J \cup K) - \{k\}} (1 - \alpha_m \alpha_k^{-1}) \qquad \forall k \in J \cup K
```

El cociente da una sola fórmula para errores y borraduras, con $v_k = \alpha_k$:

```math
e_k = \frac{\Gamma(\alpha_k^{-1})}{v_k} \cdot \frac{-\alpha_k}{(\Lambda M)'(\alpha_k^{-1})} = \frac{\Gamma(\alpha_k^{-1})}{\alpha_k \prod_{m \in (J \cup K) - \{k\}} (1 - \alpha_m \alpha_k^{-1})}
```
