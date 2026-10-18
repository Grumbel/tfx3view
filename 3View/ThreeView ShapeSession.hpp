namespace ThreeView {


	class ShapeSession
		: public Session
	{
	public:

		explicit ShapeSession(
			Range<Byte const> const & shapeFile
		);

		void draw();

	private:
		libTFX::ADF::Shape shape;
	};


} // namespace ThreeView
