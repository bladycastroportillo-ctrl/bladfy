FROM theos/theos:latest

RUN apt-get update && apt-get install -y --no-install-recommends \
        git make perl libssl-dev libplist-dev libpng-dev \
    && rm -rf /var/lib/apt/lists/*

ENV THEOS=/opt/theos
WORKDIR /work

CMD ["bash", "./build.sh"]
