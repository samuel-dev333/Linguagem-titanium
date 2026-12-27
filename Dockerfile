FROM ubuntu:26.04

LABEL org.opencontainers.image.title="Titanium compiler"
LABEL org.opencontainers.image.description="Titanium native compiler CLI"
LABEL org.opencontainers.image.source="https://github.com/samuel-dev333/Linguagem-titanium"

COPY dist/titanium/ /opt/titanium/
RUN useradd --system --uid 10001 --create-home titanium \
    && chown -R titanium:titanium /opt/titanium
USER titanium
ENV PATH="/opt/titanium/bin:${PATH}"
ENV LD_LIBRARY_PATH="/opt/titanium/lib"
ENTRYPOINT ["titc"]
