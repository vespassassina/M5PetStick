# The static musl binary is built outside and copied in: the image holds nothing else.
FROM scratch
COPY petstick /petstick
USER 1000:1000
WORKDIR /data
VOLUME /data
EXPOSE 8095
ENTRYPOINT ["/petstick"]
