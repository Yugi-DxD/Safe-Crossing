int ledVeiculo[3] = {2, 3, 4}; 
int ledPedestre[2] = {11, 12}; 
int estado = 0;

int tempoAmarelo = 2000;
int tempoVerde = 17000;
int tempoPedestre = tempoVerde;
int tempoEspera = 1000;

const int pinTrigger = 6;
const int pinEccho = 7;

// --- CONFIGURAÇÃO DA MAQUETE ---
// Real: 20.81m | Maquete: 0.2m -> Fator: 104.05
// Isso permite testar a maquete de 20cm gerando dados reais de 20.81 metros no Monitor Serial.
const float FATOR_ESCALA_MAQUETE = 104.05; 

float CalcularDistanciaVirtual();
void EstadoSemaforo(int estado);
void GerenciarTravessia(int tempoBaseTravessia);
void AtualizarSerial(int estadoAtual, float tempoTotal, float tempoDecorrido, bool temPedestre = false, float velocidade = 0.0, float tempoExtra = 0.0);
void delayComSerial(int estadoAtual, int tempoMS);

void setup()
{
  Serial.begin(9600); 
  
  pinMode(pinTrigger, OUTPUT); 
  pinMode(pinEccho, INPUT);    

  for(int i = 0 ; i < 3 ; i++)
  {
    pinMode(ledVeiculo[i], OUTPUT);
    if(i < 2) pinMode(ledPedestre[i], OUTPUT);
  }
}

void loop()
{
  estado++;
  if(estado > 4) estado = 1; 
  EstadoSemaforo(estado);
}

void AtualizarSerial(int estadoAtual, float tempoTotal, float tempoDecorrido, bool temPedestre, float velocidade, float tempoExtra) {
  Serial.print(F("[E:")); Serial.print(estadoAtual); Serial.print(F("] "));

  Serial.print(F("T:")); 
  if (tempoDecorrido < 10.0) Serial.print(F("0")); 
  Serial.print(tempoDecorrido, 1); Serial.print(F("/")); 
  if (tempoTotal < 10.0) Serial.print(F("0")); 
  Serial.print(tempoTotal, 1); Serial.print(F("s | "));

  if(estadoAtual == 3) {
    if(temPedestre) {
      Serial.print(F("PEDESTRE NA FAIXA | "));
      Serial.print(F("V:")); Serial.print(velocidade, 2); Serial.print(F("m/s | "));
      Serial.print(F("EXT:+")); Serial.print(tempoExtra, 1); Serial.print(F("s"));
    } else {
      Serial.print(F("FAIXA LIVRE       | "));
      Serial.print(F("V:-- m/s  | "));
      Serial.print(F("EXT:0.0s"));
    }
  } else {
    Serial.print(F("MONITORAMENTO OFFLINE"));
  }
  Serial.println();
}

void delayComSerial(int estadoAtual, int tempoMS) {
  float tempoTotalSec = tempoMS / 1000.0;
  float tempoDecorridoSec = 0.0;
  float deltaT = 0.2; 

  while(tempoDecorridoSec < tempoTotalSec) {
    AtualizarSerial(estadoAtual, tempoTotalSec, tempoDecorridoSec);
    delay(deltaT * 1000);
    tempoDecorridoSec += deltaT;
  }
}

// Função refatorada para evitar travamentos do HC-SR04 e aplicar a escala da maquete
float CalcularDistanciaVirtual()
{
  digitalWrite(pinTrigger, LOW);
  delayMicroseconds(2);
  digitalWrite(pinTrigger, HIGH);
  delayMicroseconds(10);
  digitalWrite(pinTrigger, LOW);

  // TIMEOUT DE 30000 microssegundos (30ms). 
  // Se o som não voltar, ele aborta para não travar o loop do semáforo.
  long duracao = pulseIn(pinEccho, HIGH, 30000);
  
  if (duracao == 0) return 999.0; // Retorna um valor fora da rua caso dê erro de leitura

  float distanciaRealMetros = duracao * 0.0001715; 
  
  // Transforma os 20cm da maquete em 20.81 metros virtuais para o cálculo matemático funcionar
  return distanciaRealMetros * FATOR_ESCALA_MAQUETE; 
}

void GerenciarTravessia(int tempoBaseTravessiaMS) 
{
  // Estas variáveis agora operam na escala do mundo real (graças ao Fator de Escala)
  float larguraAvenida = 20.81;       // Metros (m) - Atualizado para a via real         
  float limiteMinimoSensor = 2.0;       // Metros (m) - Equivale a ~2cm na maquete (Fator 104.05)     
  float limiteRuidoVelocidade = 0.05;   
  float velocidadeSeguranca = 0.3;      
  float tempoMaximoAbsoluto = 35.0;   // Aumentado para cobrir os 26.6s da Daniela  
  
  float deltaT = 0.2;                   
  
  float tempoDecorrido = 0.0; 
  float tempoAtualTravessia = tempoBaseTravessiaMS / 1000.0; 

  float distanciaAnterior = CalcularDistanciaVirtual(); 

  while(tempoDecorrido < tempoAtualTravessia) {
    bool pedestreNaFaixa = false;
    float velExibicao = 0.0;
    float tExtraExibicao = 0.0;
    
    delay(deltaT * 1000); 
    tempoDecorrido += deltaT; 

    float distanciaAtual = CalcularDistanciaVirtual(); 

    if(distanciaAtual > limiteMinimoSensor && distanciaAtual < larguraAvenida){ 
      pedestreNaFaixa = true; 
      
      float dS = abs(distanciaAnterior - distanciaAtual); 
      float velocidadeMedia = dS / deltaT; 
      velExibicao = velocidadeMedia; 
      
      float velocidadeCalculo;

      if (velocidadeMedia <= limiteRuidoVelocidade) {
        velocidadeCalculo = velocidadeSeguranca; 
      } else {
        velocidadeCalculo = velocidadeMedia;
      }

      float distanciaRestante;
      
      if (distanciaAtual < distanciaAnterior) {
        distanciaRestante = distanciaAtual;
      } else {
        distanciaRestante = larguraAvenida - distanciaAtual;
      }
    
      if (distanciaRestante > 0.0) {
        float tempoExtra = distanciaRestante / velocidadeCalculo; 
        tExtraExibicao = tempoExtra; 
    
        if((tempoDecorrido + tempoExtra) > tempoAtualTravessia){
          tempoAtualTravessia = tempoDecorrido + tempoExtra;
    
          if(tempoAtualTravessia > tempoMaximoAbsoluto){
            tempoAtualTravessia = tempoMaximoAbsoluto;
          }
        }
      }
    } 

    AtualizarSerial(3, tempoAtualTravessia, tempoDecorrido, pedestreNaFaixa, velExibicao, tExtraExibicao);
    distanciaAnterior = distanciaAtual; 
  } 
}

void EstadoSemaforo(int estado)
{
  switch(estado)
  {
    case 1: 
        digitalWrite(ledVeiculo[2], HIGH);
        digitalWrite(ledVeiculo[1], LOW);
        digitalWrite(ledVeiculo[0], LOW);
        digitalWrite(ledPedestre[1], LOW);
        digitalWrite(ledPedestre[0], HIGH);
        delayComSerial(1, tempoVerde); 
    break;

    case 2: 
        digitalWrite(ledVeiculo[2], LOW);
        digitalWrite(ledVeiculo[1], HIGH);
        digitalWrite(ledVeiculo[0], LOW);
        digitalWrite(ledPedestre[1], LOW);
        digitalWrite(ledPedestre[0], HIGH);
        delayComSerial(2, tempoAmarelo); 
        break;

    case 3: 
        digitalWrite(ledVeiculo[2], LOW);
        digitalWrite(ledVeiculo[1], LOW);
        digitalWrite(ledVeiculo[0], HIGH);
        digitalWrite(ledPedestre[1], HIGH);
        digitalWrite(ledPedestre[0], LOW);
        GerenciarTravessia(tempoPedestre);
        break;

    case 4: 
        digitalWrite(ledPedestre[1], LOW);
        digitalWrite(ledPedestre[0], HIGH);
        delayComSerial(4, tempoEspera); 
        break;
  }
}