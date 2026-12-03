// ============================================================================
//  certificados.h  —  PLANTILLA: pega aquí TUS tres archivos de AWS.
// ----------------------------------------------------------------------------
//  Al crear el Thing, AWS te dejó descargar tres archivos. Pega el contenido
//  COMPLETO de cada uno entre las marcas BEGIN/END que le corresponden:
//
//    AWS_CA_RAIZ          <- AmazonRootCA1.pem        (la autoridad de Amazon)
//    AWS_CERT_DISPOSITIVO <- *-certificate.pem.crt    (tu certificado público)
//    AWS_CLAVE_PRIVADA    <- *-private.pem.key        (tu clave: ¡SECRETA!)
//
//  *** ADVERTENCIA ***
//  La clave privada es la identidad de tu dispositivo. Si la subes a un
//  repositorio público, queda comprometida para siempre: cualquiera podrá
//  conectarse a AWS haciéndose pasar por tu ESP32 y el certificado deberá
//  desactivarse y regenerarse. Este archivo, YA RELLENO, no se comparte:
//  está en la lista de .gitignore del repositorio a propósito.
// ============================================================================
#pragma once

// --- 1. Autoridad certificadora raíz de Amazon (AmazonRootCA1.pem) ----------
static const char AWS_CA_RAIZ[] = R"EOF(
-----BEGIN CERTIFICATE-----
MIIDQTCCAimgAwIBAgITBmyfz5m/jAo54vB4ikPmljZbyjANBgkqhkiG9w0BAQsF
ADA5MQswCQYDVQQGEwJVUzEPMA0GA1UEChMGQW1hem9uMRkwFwYDVQQDExBBbWF6
b24gUm9vdCBDQSAxMB4XDTE1MDUyNjAwMDAwMFoXDTM4MDExNzAwMDAwMFowOTEL
MAkGA1UEBhMCVVMxDzANBgNVBAoTBkFtYXpvbjEZMBcGA1UEAxMQQW1hem9uIFJv
b3QgQ0EgMTCCASIwDQYJKoZIhvcNAQEBBQADggEPADCCAQoCggEBALJ4gHHKeNXj
ca9HgFB0fW7Y14h29Jlo91ghYPl0hAEvrAIthtOgQ3pOsqTQNroBvo3bSMgHFzZM
9O6II8c+6zf1tRn4SWiw3te5djgdYZ6k/oI2peVKVuRF4fn9tBb6dNqcmzU5L/qw
IFAGbHrQgLKm+a/sRxmPUDgH3KKHOVj4utWp+UhnMJbulHheb4mjUcAwhmahRWa6
VOujw5H5SNz/0egwLX0tdHA114gk957EWW67c4cX8jJGKLhD+rcdqsq08p8kDi1L
93FcXmn/6pUCyziKrlA4b9v7LWIbxcceVOF34GfID5yHI9Y/QCB/IIDEgEw+OyQm
jgSubJrIqg0CAwEAAaNCMEAwDwYDVR0TAQH/BAUwAwEB/zAOBgNVHQ8BAf8EBAMC
AYYwHQYDVR0OBBYEFIQYzIU07LwMlJQuCFmcx7IQTgoIMA0GCSqGSIb3DQEBCwUA
A4IBAQCY8jdaQZChGsV2USggNiMOruYou6r4lK5IpDB/G/wkjUu0yKGX9rbxenDI
U5PMCCjjmCXPI6T53iHTfIUJrU6adTrCC2qJeHZERxhlbI1Bjjt/msv0tadQ1wUs
N+gDS63pYaACbvXy8MWy7Vu33PqUXHeeE6V/Uq2V8viTO96LXFvKWlJbYK8U90vv
o/ufQJVtMVT8QtPHRh8jrdkPSHCa2XV4cdFyQzR1bldZwgJcJmApzyMZFo6IQ6XU
5MsI+yMRQ+hDKXJioaldXgjUkK642M4UwtBV8ob2xJNDd2ZhwLnoQdeXeGADbkpy
rqXRfboQnoZsG4q5WTP468SQvvG5
-----END CERTIFICATE-----
)EOF";

// --- 2. Certificado del dispositivo (xxxx-certificate.pem.crt) --------------
static const char AWS_CERT_DISPOSITIVO[] = R"EOF(
-----BEGIN CERTIFICATE-----
MIIDWTCCAkGgAwIBAgIUdR9+jCObr7xgccaz3kIeWccXOsEwDQYJKoZIhvcNAQEL
BQAwTTFLMEkGA1UECwxCQW1hem9uIFdlYiBTZXJ2aWNlcyBPPUFtYXpvbi5jb20g
SW5jLiBMPVNlYXR0bGUgU1Q9V2FzaGluZ3RvbiBDPVVTMB4XDTI2MTEyNTIwNDgx
MFoXDTQ5MTIzMTIzNTk1OVowHjEcMBoGA1UEAwwTQVdTIElvVCBDZXJ0aWZpY2F0
ZTCCASIwDQYJKoZIhvcNAQEBBQADggEPADCCAQoCggEBANKqrNIcblB/gdXhMCr9
LR/R6A2ttmfaebpf2NVUNl9BSBR39gAxSo3g8qsUG9YpYRq/HYc7n/GdK+XmheIB
W/k7SaoTKYBln2jAeREbd5hXP25Y3j4xDJAwpCCWhNgKVJ3Lv5jnj2R49wqUxKin
wewCkPJUYIzclQGo5ZCEPigY19DbVB/nqflNtkPM75UeVzle3Knho7Kt2K7ByEYZ
MCxX2pBJNOawoU4G/adetf4s5+Vl9GpaPw4kZKssWfhIobgdgJYM6ldmHhGmA2PS
/ZQFahL192qyZW2cL5Tl7MMESId2ai1oOYFu6KcGRdF7Gp5gj+IWYlK607ypyVyy
ebUCAwEAAaNgMF4wHwYDVR0jBBgwFoAUmUJ9KoLtAh4vuoqJiJKYxzbT9lYwHQYD
VR0OBBYEFHdsDCJiUBzMr5KOyD8CS3Rre6yWMAwGA1UdEwEB/wQCMAAwDgYDVR0P
AQH/BAQDAgeAMA0GCSqGSIb3DQEBCwUAA4IBAQCtZGJ2g+HM+Zx/0JBG30ubcP/9
C8iWvp8uy83nMIhLSXDv0XOpx/yhJBo7rPq7ymb9OwObCr6U8cqS5iHU/BFHDPD3
NEosT6I7fbQHfg2XNWn9idbm91zPyu8kbkVOPAFaFUCtaCAFiDIJ4tB7XhIVW/hU
vP72N/YiCsEcgoumkAilgv5092olQGQ1j68K+JL67oK2/TL1GBKuOsHtTzgyNeY4
9fYzlSsVfkVIQao+4lObW96L90+J+esJUn+kd3JYTDVkV4yDZX7gsqBm5qG2ZiYQ
x9ToDtqOJ1hVYz13IN3VHnOR1xxlp4nnsN69V12UHU3Hl6YHk+eg7qgDn+Me
-----END CERTIFICATE-----

)EOF";

// --- 3. Clave privada del dispositivo (xxxx-private.pem.key) -----------------
static const char AWS_CLAVE_PRIVADA[] = R"EOF(
-----BEGIN RSA PRIVATE KEY-----
MIIEpAIBAAKCAQEA0qqs0hxuUH+B1eEwKv0tH9HoDa22Z9p5ul/Y1VQ2X0FIFHf2
ADFKjeDyqxQb1ilhGr8dhzuf8Z0r5eaF4gFb+TtJqhMpgGWfaMB5ERt3mFc/blje
PjEMkDCkIJaE2ApUncu/mOePZHj3CpTEqKfB7AKQ8lRgjNyVAajlkIQ+KBjX0NtU
H+ep+U22Q8zvlR5XOV7cqeGjsq3YrsHIRhkwLFfakEk05rChTgb9p161/izn5WX0
alo/DiRkqyxZ+EihuB2AlgzqV2YeEaYDY9L9lAVqEvX3arJlbZwvlOXswwRIh3Zq
LWg5gW7opwZF0XsanmCP4hZiUrrTvKnJXLJ5tQIDAQABAoIBAB5P/KoG+UCP+Eik
LGAjKdkIRRGiyzpKT3Wn0PVxNpmiNRLs5/LDJO0hTwmazR6Vuak1krQgujTz3psn
/l+0vl0wULsuIqyc8sEJ4OG7SAwdkbz5AJGGUT52IUenINpNMju6U4lW2GUmmrVl
Dp8N9HNXMzALQBFEtBQXD2EqBh+SoGkggeaRvmRBnFokTKNl1VhdMid8ZU6cTeey
rk0bkoJrAZFFIFFmsq33f2ENIGGkJsA4dUyWSY7XeSSgmYDJBOn5poO6SdFehVxE
Gfplq9QRZx5868wuROqa/t7N+quB1Gx/N/edkH+iS0unP6lvzZxy5DDnUgVoxgZu
p84clEkCgYEA/14EDQKBOWN2/EZ5yVUhoUank/kvSFFsWzX8KRmnE3IkeJr9F901
lnpO5SRiKh9Iqd0XVLvyUHCKi1jkSgiotUMiHiAc1bBt41z/3avJy84nDpMSEv08
LkEwDtO0O8cCwQmDqlmtP1Bq6uE5pQZD4USak9AdFGERzA2grKnskv8CgYEA0zBO
DANLRCwSivoajZTIZ5hotI40XxlTZLaZC7b0ieoaFOgH0l4LWw6D/ZEI/sq71hoj
JYs78wmC1A1VhhklY3G1fnB8jb0qwgqO2SZRdGZUojHCRqvYPf2tS8L2eFCHh9z5
Tm/XNR+C2l+118adfKtdZT6r9qwkL5yqXHlRl0sCgYEAkJG7HVpjqgejXuLPI6ns
Zg9H47/YgsqF24VOgj4hliKyfwzPZ+k140DO1W6pnEslqfSetrvITL3J0WW7qCYK
zMN61y8648cEDwmhWO9eSOEmv1uHifSPU2hYOqyjhov+BSbLwW8PY561SM/FAKXx
W+Co2jGhpN3nY2v7oIR6iCUCgYEAkz4hnFSLnJtRzl30N3RdiYUEs6ZWM1vX/ecl
q7pCowl6Z8si8PQq3LCxLBB8AhFdhzgv+xQplxixg6FMWLOdkskL7n0FClmyvxlX
YWVK82oJZhBlUJqtqQL+WU00RMx4wiw6Egr+NAalWBXVFf1ffjWIZ3ebs99vV1bW
nKTlUyMCgYBpqcdqOG9le1LJmNuFSaGhHPMaPORi/OTcf58Ukp/9leHYH1XrrX4b
gNSviQ+ZnjlOmvqikZPZj5nTXppCPsNSJyv/Vzbfzqhy6mWPMIOn3JeNsfD0e8b0
8d3mJWb9Vux0vzYYOCKXPGdOeN6LQk6AKULg7bO1U0hv+iyJLOJ60w==
-----END RSA PRIVATE KEY-----
)EOF";
