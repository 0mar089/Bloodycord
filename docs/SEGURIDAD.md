# Seguridad

Bloodycord ejecuta la vista local sin credenciales de Discord. SQLite contiene la caché y las preferencias de la interfaz.

Un proyecto aislado con Blood 0.0.27 y OpenSSL 3.0.13 resolvió, comprobó y compiló `tls.openssl`. La prueba enlazó el proveedor y terminó sin abrir conexiones. La aplicación conserva su modo local. [Backend de Blood para OpenSSL](https://github.com/anomalyco/blood/blob/v0.0.27/pkg/tls/openssl/README.md)

Para una futura integración con la API documentada, las credenciales se guardarían en el almacén seguro del sistema. La integración deberá verificar certificados y nombres de servidor antes de usar credenciales reales. El acceso a los datos dependerá de los permisos que Discord conceda a la aplicación. [OAuth2 de Discord](https://docs.discord.com/developers/topics/oauth2)
