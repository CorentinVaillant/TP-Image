#include "tai.h"
#include "limace.h"
#include <assert.h>
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DEBOGAGE

#ifdef DEBOGAGE
#define DEBUG fprintf(stderr, "Fichier %s, ligne %d\n", __FILE__, __LINE__);
#else
#define DEBUG
#endif

#define AFAIRE(ValeurRetour)                                                   \
  fprintf(stderr,                                                              \
          "--> Fichier %s, ligne %d, corps de la fonction %s à écrire.\n",     \
          __FILE__, __LINE__, __func__);                                       \
  return ValeurRetour;

/*
 * Conversion d'une image couleur en une image de niveaux de gris
 * Entrée : image initiale en couleur
 * Sortie : image de niveaux de gris résultat
 */
Image RGB2Gray(Image Im) {
  assert(ImType(Im) == Color && "Take a RGB image as input");
  size_t heigth = ImNbRow(Im);
  size_t width = ImNbCol(Im);

  unsigned char **R = ImGetR(Im);
  unsigned char **G = ImGetG(Im);
  unsigned char **B = ImGetB(Im);

  Image result = ImAlloc(GrayLevel, heigth, width);

  unsigned char **result_gray = ImGetI(result);

#define R_FACT 0.299
#define G_FACT 0.587
#define B_FACT 0.114

  for (size_t i = 0; i < heigth; i++)
    for (size_t j = 0; j < width; j++)
      result_gray[i][j] = (unsigned char)round(((float)(R[i][j])) * R_FACT +
                                               ((float)(G[i][j])) * G_FACT +
                                               ((float)(B[i][j])) * B_FACT);

  return result;
}

/*
 * Binarisation d'une image de niveaux de gris par seuillage global
 * Entrées : image de niveaux de gris initiale
             seuil (niveau de gris)
 * Sortie : image binaire
 */
Image Binarization(Image Im, unsigned char Threshold) {
  assert(ImType(Im) == GrayLevel && "Take a Gray image as input");
  size_t heigth = ImNbRow(Im);
  size_t width = ImNbCol(Im);

  unsigned char **im_g = ImGetI(Im);

  Image result = ImAlloc(BitMap, heigth, width);

  unsigned char **result_b = ImGetI(result);

  for (size_t i = 0; i < heigth; i++)
    for (size_t j = 0; j < width; j++)
      result_b[i][j] = im_g[i][j] >= Threshold;

  return result;
}

/*
 * Inversion d'une image
 * Entrée : image initiale (binaire, niveaux de gris ou couleur)
 * Sortie : image résultat
 */
Image Inversion(Image Im) {

  ImageType im_type = ImType(Im);
  size_t heigth = ImNbRow(Im);
  size_t width = ImNbCol(Im);

  Image result = ImAlloc(im_type, heigth, width);

  unsigned char **im_r = NULL;
  unsigned char **im_g = NULL;
  unsigned char **im_b = NULL;

  unsigned char **im_i = NULL;

  unsigned char **res_r = NULL;
  unsigned char **res_g = NULL;
  unsigned char **res_b = NULL;

  unsigned char **res_i = NULL;

  switch (im_type) {
  case Color:
    im_r = ImGetR(Im);
    im_g = ImGetG(Im);
    im_b = ImGetB(Im);

    res_r = ImGetR(result);
    res_g = ImGetG(result);
    res_b = ImGetB(result);

    for (size_t i = 0; i < heigth; i++)
      for (size_t j = 0; j < width; j++) {
        res_r[i][j] = 255 - im_r[i][j];
        res_g[i][j] = 255 - im_g[i][j];
        res_b[i][j] = 255 - im_b[i][j];
      }

    break;
  case GrayLevel:
    im_i = ImGetI(Im);
    res_i = ImGetI(result);

    for (size_t i = 0; i < heigth; i++)
      for (size_t j = 0; j < width; j++)
        res_i[i][j] = 255 - im_i[i][j];

    break;

  case BitMap:
  default:
    im_i = ImGetI(Im);
    res_i = ImGetI(result);

    for (size_t i = 0; i < heigth; i++)
      for (size_t j = 0; j < width; j++)
        res_i[i][j] = !im_i[i][j];

    break;
  }

  return result;
}

/*
 * Calcul de l'histogramme d'une image de niveaux de gris
 * Entrée : image initiale (niveaux de gris)
 * Sortie : histogramme (matrice de int 1 x 256)
 */
Matrix Histogram(Image Im) {
  assert(ImType(Im) == GrayLevel && "Take a Gray image as input");
  Matrix result = MatCAlloc(Int, 1, 256);
  unsigned char **im_ptr = ImGetI(Im);
  int **result_ptr = MatGetInt(result);

  const size_t heigth = ImNbRow(Im);
  const size_t width = ImNbCol(Im);

  for (size_t i = 0; i < heigth; i++)
    for (size_t j = 0; j < width; j++) {
      result_ptr[0][im_ptr[i][j]] += 1;
    }

  return result;
}

/*
 * Représentation d'un histogramme sous forme d'une image
 * Entrées : histogramme (matrice de int 1 x 256) et nombre de lignes de
 * l'image résultat (une échelle des niveaux de gris de 25 lignes est ajoutée
 * sous l'histogramme)
 * Sortie : image de niveaux de gris résultat
 */
Image Hist2Im(Matrix Hist, int NbLig) {
  unsigned char **I;
  int *h, i, j, Max = 0, NbCol = 256, NbLig2 = NbLig + 25;
  Image Res;

  if (MatType(Hist) != Int)
    return NULL;
  NbLig2 = NbLig + 25;
  Res = ImCAlloc(GrayLevel, NbLig2, NbCol);
  if (Res == NULL)
    return NULL;
  h = *MatGetInt(Hist);
  for (j = 0; j < NbCol; j++)
    if (h[j] > Max)
      Max = h[j];
  I = ImGetI(Res);
  for (j = 0; j < 256; j++)
    for (i = NbLig - 1; i >= (NbLig - NbLig * h[j] / Max); i--)
      I[i][j] = 255;
  for (j = 0; j < 256; j++)
    I[NbLig][j] = 0;
  for (i = NbLig + 1; i < NbLig2; i++)
    for (j = 0; j < 256; j++)
      I[i][j] = j;
  return Res;
}

double SqD(double n) { return n * n; }

double MaxD(double x, double y) { return x > y ? x : y; }

/*
 * Calcul du seuil d'Otsu
 * Entrée : histogramme (matrice de int 1 x 256)
 * Sortie : seuil (niveau de gris) obtenu par la méthode d'Otsu
 */
unsigned char Otsu(Matrix Hist) {
  assert(MatType(Hist) == Int && "MatType(Hist) should be Int\n");
  int *hist = MatGetInt(Hist)[0];

  Matrix q = MatAlloc(Double, 2, 256);
  double **q_tab = MatGetDouble(q);
  double *q_1 = q_tab[0];
  double *q_2 = q_tab[1];

  q_1[0] = (double)(hist[0]);
  q_2[255] = (double)(hist[255]);
  for (size_t i = 1; i < 256; i++) {
    q_1[i] = q_1[i - 1] + (double)(hist[i]);
    q_2[255 - i] = q_2[255 - i + 1] + (double)(hist[255 - i]);
  }

  Matrix mu = MatAlloc(Double, 2, 256);
  double **mu_tab = MatGetDouble(mu);
  double *m_1 = mu_tab[0];
  double *m_2 = mu_tab[1];

  m_1[0] = 0.;
  m_2[255] = 0.;
  for (size_t i = 1; i < 256; i++) {
    m_1[i] = m_1[i - 1] + i * hist[i];
    m_2[255 - i] = m_2[255 - i + 1] + (255 - i) * hist[255 - i];
  }

#define EPSILON 1e-8
  for (size_t i = 0; i < 256; i++) {
    m_1[i] /= MaxD(q_1[i], EPSILON);
    m_2[255 - i] /= MaxD(q_2[255 - i], EPSILON);
  }

  unsigned char min_arg = 0;
  double min_cost = 1e300;

  for (unsigned int t = 1; t < 256; t++) {
    double cost_t = 0.;

    for (size_t k = 0; k < t; k++)
      cost_t += (double)(hist[k]) * SqD((double)(k)-m_1[t - 1]);

    for (size_t k = t; k < 256; k++)
      cost_t += (double)(hist[k]) * SqD((double)(k)-m_2[t]);

    if (cost_t < min_cost) {
      min_cost = cost_t;
      min_arg = (unsigned char)(t);
    }
  }
  MatFree(&q);
  MatFree(&mu);
  return min_arg;
}

/*
 * Calcul de l'histogramme cumulé à partir de l'histogramme
 * Entrée : histogramme (matrice de int 1 x 256)
 * Sortie : histogramme cumulé (matrice de int 1 x 256)
 */
Matrix Hist2CumHist(Matrix Hist) {

  assert(MatNbRow(Hist) == 1 && MatNbCol(Hist) == 256 &&
         "Should be a vector of dimension 1x256");

  Matrix result = MatCopy(Hist);
  int **result_tab = MatGetInt(result);
  for (size_t i = 1; i < 256; i++) {
    result_tab[0][i] += result_tab[0][i - 1];
  }
  return result;
}

/*
 * Application d'une transformation ponctuelle à une image de niveaux de gris
 * Entreés : image initiale (niveaux de gris) et
 * transformation ponctuelle (matrice de int 1 x 256)
 * Sortie : image de niveaux de gris transformée
 */
Image AppLUT(Image Im, Matrix LUT) {
  Image result = ImCopy(Im);
  unsigned char **result_tab = ImGetI(result);
  int heigth = ImNbRow(Im);
  int width = ImNbCol(Im);

  int **lut_tab = MatGetInt(LUT);

  for (int i = 0; i < heigth; i++)
    for (int j = 0; j < width; j++) {
      unsigned char level = result_tab[i][j];
      result_tab[i][j] = lut_tab[0][level];
    }

  return result;
}

/*
 * Spécification d'histogramme
 * Entrées : histogramme cumulé de l'image et histogramme cumulé desiré
 * (on suppose que le dernier élément des deux histogrammes cumulés sont
 * les mêmes, c'est-à-dire qu'ils décrivent des images contenant le même nombre
 * de pixels)
 * Sortie : transformation ponctuelle (matrice 1 x 256)
 */
Matrix HistSpecif(Matrix CumHist, Matrix DesCumHist) { //! not working
  Matrix result = MatCAlloc(Int, 1, 256);
  int *result_tab = MatGetInt(result)[0];

  int *cum_hist_tab = MatGetInt(CumHist)[0];
  int *des_cum_hist_tab = MatGetInt(DesCumHist)[0];

  for (size_t i = 0; i < 256; i++) {
    int result_gray_level = 0;
    while (result_gray_level < 255 &&
           des_cum_hist_tab[result_gray_level + 1] <= cum_hist_tab[i]) {
        result_gray_level++;
    }
    result_tab[i] = result_gray_level;
}

  return result;
}

/*
 * Vérification de la validité d'une matrice représentant un élément
 * structurant binaire (pour l'érosion, la dilatation, etc.)
 * Entrée : matrice représentant un élément structurant
 * Sortie : 0 si la matrice est valide,
            SE_NOT_ODD si son nombre de lignes ou de colonnes n'est pas impair
            SE_NOT_INT si elle ne contient pas que des entiers
            SE_NOT_BIN si elle ne contient pas que des 0 et des 1
*/
int NotValidBinSE(Matrix StructuringElement) {
  int **ES, NbLig, NbCol, i, j;

  if (MatType(StructuringElement) != Int)
    return SE_NOT_INT;
  NbLig = MatNbRow(StructuringElement);
  if ((NbLig % 2) != 1)
    return SE_NOT_ODD;
  NbCol = MatNbCol(StructuringElement);
  if ((NbCol % 2) != 1)
    return SE_NOT_ODD;
  ES = MatGetInt(StructuringElement);
  for (i = 0; i < NbLig; i++)
    for (j = 0; j < NbCol; j++)
      if (ES[i][j] != 0 && ES[i][j] != 1)
        return SE_NOT_BIN;
  return 0;
}

/*
 * Vérification de la validité d'une matrice représentant un élément
 * structurant ternaire (pour la transformation "tout ou rien")
 * Entrée : matrice représentant un élément structurant
 * Sortie : 0 si la matrice est valide,
            SE_NOT_ODD si son nombre de lignes ou de colonnes n'est pas impair
            SE_NOT_INT si elle ne contient pas que des entiers
            SE_NOT_TERN si elle ne contient pas que des 0, des 1 et des 2
*/
int NotValidTernSE(Matrix StructuringElement) {
  int **ES, NbLig, NbCol, i, j;

  if (MatType(StructuringElement) != Int)
    return SE_NOT_INT;
  NbLig = MatNbRow(StructuringElement);
  if ((NbLig % 2) != 1)
    return SE_NOT_ODD;
  NbCol = MatNbCol(StructuringElement);
  if ((NbCol % 2) != 1)
    return SE_NOT_ODD;
  ES = MatGetInt(StructuringElement);
  for (i = 0; i < NbLig; i++)
    for (j = 0; j < NbCol; j++)
      if (ES[i][j] != 0 && ES[i][j] != 1 && ES[i][j] != 2)
        return SE_NOT_TERN;
  return 0;
}

/*
 * Amincissement d'une image binaire
 * Entreés : image binaire initiale et élément structurant (matrice de int
 * contenant uniquement des 0, des 1 et des 2 signifiant "peu importe")
 * Sortie : image binaire transformée
 */
Image Thinning(Image Im, Matrix StructuringElement) { AFAIRE(NULL); }
