FROM ubuntu:24.04

# Копируем готовый deb-пакет в контейнер
COPY dist/gzpack_0.3.0_amd64.deb /tmp/app.deb

# Устанавливаем пакет и curl (для HEALTHCHECK)
RUN apt-get update \
    && apt-get install -y --no-install-recommends /tmp/app.deb curl \
    && rm -rf /var/lib/apt/lists/* /tmp/app.deb

# Запуск от непривилегированного пользователя (числовой UID)
USER 10001

ENV APP_PORT=8080
EXPOSE 8080

# Проверка работоспособности сервера
HEALTHCHECK --interval=30s --timeout=3s \
  CMD curl -fs http://localhost:8080/health || exit 1

# Запускаем наш сервер
CMD ["gzpack", "serve"]
