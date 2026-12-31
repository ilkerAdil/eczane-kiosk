FROM ubuntu:24.04
RUN apt-get update && apt-get install -y --no-install-recommends gcc make libc6-dev procps && rm -rf /var/lib/apt/lists/*
WORKDIR /opt/eczane
COPY Makefile kur.sh baslat.sh ./
COPY src ./src
RUN make && sh kur.sh
CMD ["sh", "/opt/eczane/baslat.sh"]
