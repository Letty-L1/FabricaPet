#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>
#include <MAX6675.h>

// LCD 16x2 I2C (endereçamento 0x27 comum)
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Servo objetos
Servo servo1, servo2, servo3;

// Botões
const int btnEnter = 2;  // botão ENTER
const int btnAdd = 3;    // botão ADD
const int btnSub = 4;    // botão SUB
const int btnMenu = 5;   // botão MENU

// Estados do sistema
enum Estado {
  TELA_INICIAL,
  ESCOLHER_TEMP,
  CONFIRMAR,
  AQUECENDO,
  PRONTO,
  MENU_CONFIG,
  AJUSTAR_TEMP,
  AJUSTAR_VELOCIDADE,
  RODANDO
};

Estado estado = TELA_INICIAL;

// Variáveis do sistema
int temperatura = 25;         // temperatura desejada (padrão 25ºC)
int tempAtual = 0;            // temperatura atual medida pelo MAX6675
int velocidadeMotor = 0;      // velocidade motor 0-255 (0 = parado)
bool servosAcionados = false;

int menuIndex = 0;            // para menu de configurações

// Definição dos pinos MAX6675
int thermoDO = 12;  // Pino DO (Data Out) do MAX6675
int thermoCS = 10;  // Pino CS (Chip Select) do MAX6675
int thermoCLK = 13; // Pino CLK (Clock) do MAX6675

// Relé para controlar a resistência
const int relePin = 9; // Pino para o relé

// Criação do objeto MAX6675
MAX6675 thermocouple(thermoCLK, thermoCS, thermoDO);

// Variáveis de controle de debounce
unsigned long lastDebounce = 0; // Tempo do último acionamento do botão
unsigned long debounceDelay = 50; // Delay para debounce (em milissegundos)

void setup() {
  pinMode(btnEnter, INPUT_PULLUP);
  pinMode(btnAdd, INPUT_PULLUP);
  pinMode(btnSub, INPUT_PULLUP);
  pinMode(btnMenu, INPUT_PULLUP);
  pinMode(relePin, OUTPUT);

  lcd.init();
  lcd.backlight();

  servo1.attach(6);
  servo2.attach(7);
  servo3.attach(8);

  digitalWrite(relePin, LOW); // Relé desligado inicialmente

  mostrarTelaInicial();
}

void loop() {
  if (millis() - lastDebounce > debounceDelay) {
    if (digitalRead(btnEnter) == LOW) {
      lastDebounce = millis();
      handleEnter();
    }
    if (digitalRead(btnAdd) == LOW) {
      lastDebounce = millis();
      handleAdd();
    }
    if (digitalRead(btnSub) == LOW) {
      lastDebounce = millis();
      handleSub();
    }
    if (digitalRead(btnMenu) == LOW) {
      lastDebounce = millis();
      handleMenu();
    }
  }

  // Leitura da temperatura real (MAX6675)
  tempAtual = thermocouple.getCelsius();

  // Mostrar a temperatura atual no LCD (para debug)
  if (estado == AQUECENDO) {
    lcd.clear();
        lcd.setCursor(0, 1);
    lcd.print("Temp Atual: ");
    lcd.print(tempAtual);
    lcd.setCursor(0, 0);
    lcd.print("Temp Set: ");
    lcd.print(temperatura);
  }

  // Controle do relé (para a resistência)
  if (estado == AQUECENDO) {
    if (tempAtual < temperatura) {
      digitalWrite(relePin, HIGH); // Relé ligado (aquecendo)
    } else {
      digitalWrite(relePin, LOW); // Relé desligado (temperatura atingida)
      if (!servosAcionados) {
        servosAcionados = true;
        velocidadeMotor = 100;  // Velocidade inicial após aquecer
        mostrarOkEAcionarServos();
      }
    }
  }

  // Quando a temperatura cair 30°C abaixo da temperatura definida, o relé é acionado novamente
  if (tempAtual < temperatura - 30) {
    digitalWrite(relePin, HIGH); // Relé ligado
  }

  // Ação dos servos enquanto o sistema estiver em "RODANDO"
  if (estado == RODANDO) {
    if (velocidadeMotor > 0) {
      int delayServo = map(velocidadeMotor, 1, 255, 2000, 100); // maior velocidade = menor delay

      servo1.write(180);
      servo2.write(180);
      servo3.write(180);
      delay(delayServo);

      servo1.write(0);
      servo2.write(0);
      servo3.write(0);
      delay(delayServo);
    } else {
      // Motor parado: servo na posição neutra (90°)
      servo1.write(90);
      servo2.write(90);
      servo3.write(90);
    }
  }
}

// Funções de controle dos botões

void handleEnter() {
  switch (estado) {
    case TELA_INICIAL:
      estado = ESCOLHER_TEMP;
      mostrarEscolhaTemperatura();
      break;
    case ESCOLHER_TEMP:
      estado = CONFIRMAR;
      mostrarConfirmacao();
      break;
    case CONFIRMAR:
      estado = AQUECENDO;
      tempAtual = 0;
      servosAcionados = false;
      mostrarAquecimento();
      break;
    case MENU_CONFIG:
      if (menuIndex == 0) {
        estado = AJUSTAR_TEMP;
        mostrarAjusteTemperatura();
      } else {
        estado = AJUSTAR_VELOCIDADE;
        mostrarAjusteVelocidade();
      }
      break;
    case AJUSTAR_TEMP:
      estado = MENU_CONFIG; // volta ao menu após ajuste temperatura
      mostrarMenuConfig();
      break;
    case AJUSTAR_VELOCIDADE:
      estado = MENU_CONFIG; // volta ao menu após ajuste velocidade
      mostrarMenuConfig();
      break;
    case RODANDO:
      pararSistema();
      break;
  }
}

void handleAdd() {
  switch (estado) {
    case ESCOLHER_TEMP:
      if (temperatura < 300) {  // limite máximo temperatura
        temperatura++;
        mostrarEscolhaTemperatura();
      }
      break;
    case AJUSTAR_TEMP:
      if (temperatura < 300) {
        temperatura++;
        mostrarAjusteTemperatura();
      }
      break;
    case AJUSTAR_VELOCIDADE:
      if (velocidadeMotor < 255) {
        velocidadeMotor += 5;
        mostrarAjusteVelocidade();
      }
      break;
    case MENU_CONFIG:
      menuIndex = (menuIndex + 1) % 2;
      mostrarMenuConfig();
      break;
  }
}

void handleSub() {
  switch (estado) {
    case ESCOLHER_TEMP:
      if (temperatura > 0) {
        temperatura--;
        mostrarEscolhaTemperatura();
      }
      break;
    case AJUSTAR_TEMP:
      if (temperatura > 0) {
        temperatura--;
        mostrarAjusteTemperatura();
      }
      break;
    case AJUSTAR_VELOCIDADE:
      if (velocidadeMotor > 0) {
        velocidadeMotor -= 5;
        mostrarAjusteVelocidade();
      }
      break;
    case MENU_CONFIG:
      menuIndex = (menuIndex + 1) % 2;
      mostrarMenuConfig();
      break;
  }
}

void handleMenu() {
  switch (estado) {
    case RODANDO:
      estado = MENU_CONFIG;
      mostrarMenuConfig();
      break;
    case MENU_CONFIG:
    case AJUSTAR_TEMP:
    case AJUSTAR_VELOCIDADE:
      estado = RODANDO;
      mostrarFinalPosOk();
      break;
    default:
      estado = TELA_INICIAL;
      mostrarTelaInicial();
      break;
  }
}

// Funções para mostrar na tela LCD

void mostrarTelaInicial() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Sistema Pronto");
  lcd.setCursor(0, 1);
  lcd.print("Pressione ENTER");
}

void mostrarEscolhaTemperatura() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Temperatura: ");
  lcd.setCursor(0, 1);
  lcd.print(temperatura);
  lcd.print(" C");
  lcd.setCursor(11, 1);
  lcd.print("ENTER = Confirmar");
}

void mostrarConfirmacao() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Confirmar Temp?");
  lcd.setCursor(0, 1);
  lcd.print("ENTER = Sim");
}

void mostrarAquecimento() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Aquecendo...");
  lcd.setCursor(0, 1);
  lcd.print("Temp Atual: ");
  lcd.print(tempAtual);
}

void mostrarOkEAcionarServos() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("OK - Iniciando");
  lcd.setCursor(0, 1);
  lcd.print("Servos Acionados");
}

void mostrarAjusteTemperatura() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Ajuste Temp:");
  lcd.setCursor(0, 1);
  lcd.print(temperatura);
}

void mostrarAjusteVelocidade() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Ajuste Veloc:");
  lcd.setCursor(0, 1);
  lcd.print(velocidadeMotor);
}

void mostrarMenuConfig() {
  lcd.clear();
  lcd.setCursor(0, 0);
  if (menuIndex == 0) {
    lcd.print("> Temp Ajuste");
  } else {
    lcd.print("> Veloc Ajuste");
  }
}

void mostrarFinalPosOk() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Finalizado!");
  lcd.setCursor(0, 1);
  lcd.print("Sistema Parado");
}

void pararSistema() {
  servo1.write(90);
  servo2.write(90);
  servo3.write(90);
  velocidadeMotor = 0;
  servosAcionados = false;
  digitalWrite(relePin, LOW); // Desliga o relé
  estado = TELA_INICIAL;
  mostrarTelaInicial();
}
